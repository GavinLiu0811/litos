/**
 * @file dps280_spi.c
 * @brief DPS280 SPI 六轴 IMU 传感器驱动（基于 MPU6000 兼容寄存器映射）
 * @author litos
 * @date 2021
 *
 * ChangeLog:
 * - 2021: Initial version
 *
 * 本驱动通过 SPI 接口与 DPS280（兼容 MPU6000）IMU 通信，
 * 读取加速度计、陀螺仪和温度数据。
 */

#include "hal_spi.h"
#include "hal_sensor.h"
#include "stm32f4xx.h"

/**
 * @brief 向 DPS280 寄存器写入一个字节
 * @param[in] dev HAL 设备指针
 * @param[in] reg 寄存器地址
 * @param[in] dat 要写入的数据
 */
static void dps280_write_reg(struct hal_dev_s *dev,uint8_t reg,uint8_t dat)
{
    struct hal_spi_msg_s msg;
    uint8_t send_buffer[2];
    uint8_t recv_buffer[2];

    msg.recv_buffer = recv_buffer;
    msg.send_buffer = send_buffer;
    msg.length      = 2U;
    msg.cs_release  = 1U;
    msg.cs_take     = 1U;

    send_buffer[0] =  reg;
    send_buffer[1] = dat;

    (void)hal_spi_transfer(dev,&msg);
}

/**
 * @brief 从 DPS280 寄存器读取一个字节
 * @param[in]  dev HAL 设备指针
 * @param[in]  reg 寄存器地址
 * @param[out] dat 读取的数据缓冲区
 */
static void dps280_read_reg(struct hal_dev_s *dev,uint8_t reg,uint8_t *dat)
{
    struct hal_spi_msg_s msg;
    uint8_t send_buffer[2];
    uint8_t recv_buffer[2];

    msg.recv_buffer = recv_buffer;
    msg.send_buffer = send_buffer;
    msg.length      = 2U;
    msg.cs_release  = 1U;
    msg.cs_take     = 1U;

    send_buffer[0] = (uint8_t)(0x80U | (uint32_t)reg);
    send_buffer[1] = 0x00U;
    (void)hal_spi_transfer(dev,&msg);

    *dat = recv_buffer[1];
}

/**
 * @brief 初始化 DPS280 相关 GPIO 引脚
 *
 * 配置中断输入引脚和片选输出引脚。
 */
static void dps280_pin_init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_AHB1PeriphClockCmd(MPU6000_INT_CLK | MPU6000_CSM_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin = MPU6000_INT_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN  ;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(MPU6000_INT_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = MPU6000_CSM_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT  ;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(MPU6000_CSM_PORT, &GPIO_InitStructure);
}

/**
 * @brief 拉低片选信号，选中 DPS280 设备
 */
static void dps280_cs_take(void)
{
    GPIO_ResetBits(MPU6000_CSM_PORT,MPU6000_CSM_PIN);
}

/**
 * @brief 拉高片选信号，释放 DPS280 设备
 */
static void dps280_cs_release(void)
{
    GPIO_SetBits(MPU6000_CSM_PORT,MPU6000_CSM_PIN);
}

/**
 * @brief 从 DPS280 连续读取多个寄存器
 * @param[in]  dev HAL 设备指针
 * @param[in]  reg 起始寄存器地址
 * @param[out] buff 读取数据缓冲区
 * @param[in]  num  要读取的字节数
 */
static void dps280_read_multi(struct hal_dev_s *dev,uint8_t reg, uint8_t *buff, uint8_t num)
{
    uint8_t cmd = (uint8_t)(0x80U | (uint32_t)reg);
    struct hal_spi_msg_s msg;

    msg.recv_buffer = NULL;
    msg.send_buffer = &cmd;
    msg.length      = 1U;
    msg.cs_take     = 1U;
    msg.cs_release  = 0U;

    (void)hal_spi_transfer(dev,&msg);

    msg.recv_buffer = buff;
    msg.send_buffer = NULL;
    msg.length      = (unsigned int)num;
    msg.cs_take     = 0U;
    msg.cs_release  = 1U;

    (void)hal_spi_transfer(dev,&msg);
}

/**
 * @brief 微秒级延时（软件延时循环）
 * @param[in] ms 延时计数
 */
static void dps280_delay_us(uint32_t ms)
{
    volatile int i;
    {
        volatile int j;

        for(i = (int)ms; i > 0; i--) {
            for(j = 20; j > 0; j--) {
            }
        }
    }
}

/**
 * @brief DPS280 IMU 配置结构体
 *
 * 存储加速度计和陀螺仪的量程及比例因子。
 */
struct dps280_config_s{
    float acc_range;   /**< 加速度计量程 (G) */
    float gyro_range;  /**< 陀螺仪量程 (dps) */
    float acc_scale;   /**< 加速度计比例因子 */
    float gyro_scale;  /**< 陀螺仪比例因子 */
};

/**
 * @brief 将 HAL 设备指针转换为 SPI 设备指针
 * @param[in] dev HAL 设备指针
 * @return SPI 设备指针
 */
static struct hal_spi_dev_s *dps280_dev_to_spidev(struct hal_dev_s *dev)
{
    struct hal_spi_dev_s *spidev;
    (void)memcpy(&spidev, &dev, sizeof(spidev));
    return spidev;
}

/**
 * @brief 将缓冲区指针转换为 IMU 报告结构体指针
 * @param[in] buffer 数据缓冲区指针
 * @return imu_report_s 结构体指针
 */
static struct imu_report_s *dps280_buffer_to_report(void *buffer)
{
    struct imu_report_s *report;
    (void)memcpy(&report, &buffer, sizeof(report));
    return report;
}

/**
 * @brief 将私有数据指针转换为 DPS280 配置结构体指针
 * @param[in] priv_data 私有数据指针
 * @return dps280_config_s 结构体指针
 */
static struct dps280_config_s *dps280_priv_data_to_config(void *priv_data)
{
    struct dps280_config_s *config;
    (void)memcpy(&config, &priv_data, sizeof(config));
    return config;
}

/**
 * @brief 初始化 DPS280 IMU 传感器
 *
 * 执行引脚初始化、芯片 ID 校验、复位、时钟源选择、
 * I2C 接口禁用、采样率和量程配置。
 * @param[in] dev HAL 设备指针
 * @return 0 成功, -1 失败
 */
static int dps280_init(struct hal_dev_s *dev)
{
    uint8_t reg_val;
    int ret = 0;
    struct hal_spi_dev_s *spidev;

    spidev = dps280_dev_to_spidev(dev);

    dps280_pin_init();

    spidev->cfg.speed = 1000000;
    (void)hal_spi_configure(dev,&spidev->cfg);

    dps280_read_reg(dev,MPU_RA_WHO_AM_I,&reg_val);

    if(reg_val != MPU6000_WHO_AM_I_VALUE){
        ret = -1;
    }
    if(ret == 0){
        dps280_write_reg(dev,MPU_RA_PWR_MGMT_1,BIT_H_RESET);
        dps280_delay_us(15000U);
        dps280_write_reg(dev,MPU_RA_SIGNAL_PATH_RESET,BIT_GYRO | BIT_ACC | BIT_TEMP);
        dps280_delay_us(15000U);
        dps280_write_reg(dev,MPU_RA_PWR_MGMT_1,MPU_CLK_SEL_PLLGYROZ);
        dps280_delay_us(15U);
        dps280_write_reg(dev, MPU_RA_USER_CTRL, BIT_I2C_IF_DIS);
        dps280_delay_us(15U);
        dps280_write_reg(dev, MPU_RA_PWR_MGMT_2, 0x00);
        dps280_delay_us(15U);
        dps280_write_reg(dev, MPU_RA_SMPLRT_DIV, 0x00);
        dps280_delay_us(15U);
        dps280_write_reg(dev, MPU_RA_GYRO_CONFIG, BITS_FS_2000DPS);
        dps280_delay_us(15U);
        dps280_write_reg(dev, MPU_RA_ACCEL_CONFIG, BITS_FS_8G);
        dps280_delay_us(15U);

        spidev->cfg.speed = 10000000;
        (void)hal_spi_configure(dev,&spidev->cfg);
    }

    return ret;
}

/**
 * @brief 打开 DPS280 设备
 * @param[in] dev   HAL 设备指针
 * @param[in] oflag 打开标志
 * @return dps280_init 的返回值
 */
static int dps280_open(struct hal_dev_s *dev, uint16_t oflag)
{
    (void)dev;
    (void)oflag;
    return dps280_init(dev);
}

/**
 * @brief 关闭 DPS280 设备
 * @param[in] dev HAL 设备指针
 * @return 0 成功
 */
static int dps280_close(struct hal_dev_s *dev)
{
    (void)dev;
    (void)printf("close dps280 ok\n");
    return 0;
}

/**
 * @brief 读取 DPS280 传感器的加速度、陀螺仪和温度数据
 *
 * 通过多字节读取一次性获取 14 字节原始数据，
 * 转换为物理单位后填入 IMU 报告结构体。
 * @param[in]  dev    HAL 设备指针
 * @param[out] buffer IMU 报告缓冲区
 * @param[in]  size   缓冲区大小
 * @param[in]  pos    读取位置（未使用）
 * @return size（全部读取）
 */
static int dps280_read(struct hal_dev_s *dev, void *buffer, int size,int pos)
{
    int i = 0;
    uint8_t buff[14];
    int16_t acc[3];
    int16_t temp;
    int16_t gyro[3];
    struct imu_report_s *imu;
    struct dps280_config_s *config;
    int read_num = size / (int)sizeof(struct imu_report_s);

    imu = dps280_buffer_to_report(buffer);
    config = dps280_priv_data_to_config(dev->priv_data);

    (void)pos;

    for(i = 0; i < read_num;i++){
        dps280_read_multi(dev, MPU_RA_ACCEL_XOUT_H,buff,14);
        /* cppcheck-suppress misra-c2012-10.8 */
        acc[0]  = (int16_t)(((uint16_t)buff[0] << 8U) | (uint16_t)buff[1]);
        /* cppcheck-suppress misra-c2012-10.8 */
        acc[1]  = (int16_t)(((uint16_t)buff[2] << 8U) | (uint16_t)buff[3]);
        /* cppcheck-suppress misra-c2012-10.8 */
        acc[2]  = (int16_t)(((uint16_t)buff[4] << 8U) | (uint16_t)buff[5]);
        /* cppcheck-suppress misra-c2012-10.8 */
        temp    = (int16_t)(((uint16_t)buff[6] << 8U) | (uint16_t)buff[7]);
        /* cppcheck-suppress misra-c2012-10.8 */
        gyro[0] = (int16_t)(((uint16_t)buff[8] << 8U) | (uint16_t)buff[9]);
        /* cppcheck-suppress misra-c2012-10.8 */
        gyro[1] = (int16_t)(((uint16_t)buff[10] << 8U) | (uint16_t)buff[11]);
        /* cppcheck-suppress misra-c2012-10.8 */
        gyro[2] = (int16_t)(((uint16_t)buff[12] << 8U) | (uint16_t)buff[13]);

        imu->acc.data[0] = (float)acc[0] * config->acc_scale;
        imu->acc.data[1] = (float)acc[1] * config->acc_scale;
        imu->acc.data[2] = (float)acc[2] * config->acc_scale;

        imu->gyro.data[0] = (float)gyro[0] * config->gyro_scale;
        imu->gyro.data[1] = (float)gyro[1] * config->gyro_scale;
        imu->gyro.data[2] = (float)gyro[2] * config->gyro_scale;

        imu->acc.temperature  = 36.53f + (float)temp / 340.0f;
        imu->gyro.temperature = imu->acc.temperature;

        imu++;
    }
    return size;
}

/**
 * @brief 写 DPS280 设备（调试输出）
 * @param[in] dev    HAL 设备指针
 * @param[in] buffer 写入数据指针
 * @param[in] size   数据大小
 * @param[in] pos    写入位置
 * @return size
 */
static int dps280_write(struct hal_dev_s *dev, const void *buffer, int size,int pos)
{
    (void)dev;
    (void)buffer;
    (void)pos;
    (void)printf("write dps280: %d\n",size);
    return size;
}

/**
 * @brief DPS280 设备 IO 控制
 * @param[in] dev  HAL 设备指针
 * @param[in] cmd  控制命令
 * @param[in] args 命令参数
 * @return 0
 */
static int dps280_ioctl(struct hal_dev_s *dev, uint8_t cmd, void *args)
{
    (void)dev;
    (void)cmd;
    (void)args;
    (void)printf("ioctl dps280 OK\n");
    return 0;
}

/**
 * @brief 注册 DPS280 SPI 设备
 *
 * 初始化 SPI 配置、CS 回调函数和 IMU 量程比例因子，
 * 然后通过 HAL SPI 框架注册设备。
 * @return 0 成功
 */
static int dps280_register(void)
{
    static struct hal_spi_dev_s dps280_spi;
    static struct dps280_config_s dps280_config;

    dps280_spi.port       = 0;
    dps280_spi.cfg.speed  = 10000000;
    dps280_spi.cfg.mode   = HAL_SPI_MODE_3 | HAL_SPI_MSB;
    dps280_spi.cfg.width  = 8;
    dps280_spi.cs_take    = dps280_cs_take;
    dps280_spi.cs_release = dps280_cs_release;

    dps280_spi.dev.init  = dps280_init;
    dps280_spi.dev.open  = dps280_open;
    dps280_spi.dev.close = dps280_close;
    dps280_spi.dev.read  = dps280_read;
    dps280_spi.dev.write = dps280_write;
    dps280_spi.dev.ioctl = dps280_ioctl;

    dps280_config.acc_range  = 8.0f;
    dps280_config.gyro_range = 2000.0f;
    dps280_config.acc_scale  = dps280_config.acc_range * 9.8f / 32767.0f;
    dps280_config.gyro_scale = dps280_config.gyro_range / 57.3f / 32767.0f;
    dps280_spi.dev.priv_data = &dps280_config;

    (void)hal_spi_device_register(&dps280_spi,"dps280",HAL_O_RDWR | HAL_DEV_STANDALONE);
    return 0;
}
