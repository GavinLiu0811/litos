/**
 * @file ICM20789.c
 * @brief ICM-20789 SPI 六轴 IMU 传感器驱动
 * @author litos
 * @date 2021
 *
 * ChangeLog:
 * - 2021: Initial version
 *
 * 本驱动通过 SPI 接口与 InvenSense ICM-20789 IMU 通信，
 * 支持加速度计、陀螺仪和内部温度传感器数据读取。
 */

#include "hal_spi.h"
#include "hal_sensor.h"
#include "stm32f4xx.h"

/**
 * @defgroup ICM20789_Registers ICM20789 Register Addresses
 * @brief ICM-20789 寄存器地址定义
 * @{
 */
/* Register addresses */
enum {
    ICM_XG_OFFS_TC        = 0x00U,
    ICM_YG_OFFS_TC        = 0x01U,
    ICM_ZG_OFFS_TC        = 0x02U,
    ICM_XG_OFFS_USRH      = 0x13U,
    ICM_XG_OFFS_USRL      = 0x14U,
    ICM_YG_OFFS_USRH      = 0x15U,
    ICM_YG_OFFS_USRL      = 0x16U,
    ICM_ZG_OFFS_USRH      = 0x17U,
    ICM_ZG_OFFS_USRL      = 0x18U,
    ICM_SMPLRT_DIV        = 0x19U,
    ICM_CONFIG            = 0x1AU,
    ICM_GYRO_CONFIG       = 0x1BU,
    ICM_ACCEL_CONFIG      = 0x1CU,
    ICM_ACCEL_CONFIG2     = 0x1DU,
    ICM_LP_MODE_CTL       = 0x1EU,
    ICM_ACCEL_WOM_X_THR   = 0x20U,
    ICM_ACCEL_WOM_Y_THR   = 0x21U,
    ICM_ACCEL_WOM_Z_THR   = 0x22U,
    ICM_FIFO_EN           = 0x23U,
    ICM_INT_PIN_CFG       = 0x37U,
    ICM_INT_ENABLE        = 0x38U,
    ICM_DMP_INT_STATUS    = 0x39U,
    ICM_INT_STATUS        = 0x3AU,
    ICM_ACCEL_XOUT_H      = 0x3BU,
    ICM_ACCEL_XOUT_L      = 0x3CU,
    ICM_ACCEL_YOUT_H      = 0x3DU,
    ICM_ACCEL_YOUT_L      = 0x3EU,
    ICM_ACCEL_ZOUT_H      = 0x3FU,
    ICM_ACCEL_ZOUT_L      = 0x40U,
    ICM_TEMP_OUT_H        = 0x41U,
    ICM_TEMP_OUT_L        = 0x42U,
    ICM_GYRO_XOUT_H       = 0x43U,
    ICM_GYRO_XOUT_L       = 0x44U,
    ICM_GYRO_YOUT_H       = 0x45U,
    ICM_GYRO_YOUT_L       = 0x46U,
    ICM_GYRO_ZOUT_H       = 0x47U,
    ICM_GYRO_ZOUT_L       = 0x48U,
    ICM_SIGNAL_PATH_RESET = 0x68U,
    ICM_ACCEL_INTEL_CTRL  = 0x69U,
    ICM_USER_CTRL         = 0x6AU,
    ICM_PWR_MGMT_1        = 0x6BU,
    ICM_PWR_MGMT_2        = 0x6CU,
    ICM_FIFO_COUNTH       = 0x72U,
    ICM_FIFO_COUNTL       = 0x73U,
    ICM_FIFO_R_W          = 0x74U,
    ICM_WHO_AM_I          = 0x75U,
    ICM_XA_OFFS_H         = 0x77U,
    ICM_XA_OFFS_L         = 0x78U,
    ICM_YA_OFFS_H         = 0x7AU,
    ICM_YA_OFFS_L         = 0x7BU,
    ICM_ZA_OFFS_H         = 0x7DU,
    ICM_ZA_OFFS_L         = 0x7EU,
    icm20789_WHO_AM_I_VALUE = 0x03U
};

/** @} */

/**
 * @defgroup ICM20789_BitMasks ICM20789 Bit Masks
 * @brief ICM-20789 寄存器位掩码定义
 * @{
 */
/* Bit masks */
enum {
    BITS_SLEEP                = 0x40U,
    BITS_H_RESET              = 0x80U,
    BITS_CLKSEL               = 0x07U,
    ICM_CLK_SEL_PLLGYROX      = 0x01U,
    ICM_CLK_SEL_PLLGYROZ      = 0x03U,
    MPU_EXT_SYNC_GYROX        = 0x02U,
    BITS_FS_250DPS            = 0x00U,
    BITS_FS_500DPS            = 0x08U,
    BITS_FS_1000DPS           = 0x10U,
    BITS_FS_2000DPS           = 0x18U,
    BITS_FS_2G                = 0x00U,
    BITS_FS_4G                = 0x08U,
    BITS_FS_8G                = 0x10U,
    BITS_FS_16G               = 0x18U,
    BITS_FS_MASK              = 0x18U,
    BITS_DLPF_CFG_256HZ       = 0x00U,
    BITS_DLPF_CFG_188HZ       = 0x01U,
    BITS_DLPF_CFG_98HZ        = 0x02U,
    BITS_DLPF_CFG_42HZ        = 0x03U,
    BITS_DLPF_CFG_20HZ        = 0x04U,
    BITS_DLPF_CFG_10HZ        = 0x05U,
    BITS_DLPF_CFG_5HZ         = 0x06U,
    BITS_DLPF_CFG_2100HZ_NOLPF = 0x07U,
    BITS_DLPF_CFG_MASK        = 0x07U,
    BIT_INT_ANYRD_2CLEAR      = 0x10U,
    BIT_RAW_RDY_EN            = 0x01U,
    BIT_I2C_IF_DIS            = 0x10U,
    BIT_INT_STATUS_DATA       = 0x01U,
    BIT_GYRO                  = 0x04U,
    BIT_ACC                   = 0x02U,
    BIT_TEMP                  = 0x01U
};

/** @} */

/* Forward declarations */
/**
 * @brief 向 ICM20789 寄存器写入一个字节
 * @param[in] dev HAL 设备指针
 * @param[in] reg 寄存器地址
 * @param[in] dat 要写入的数据
 */
static void icm20789_write_reg(struct hal_dev_s *dev, uint8_t reg, uint8_t dat);
/**
 * @brief 从 ICM20789 寄存器读取一个字节
 * @param[in]  dev HAL 设备指针
 * @param[in]  reg 寄存器地址
 * @param[out] dat 读取的数据缓冲区
 */
static void icm20789_read_reg(struct hal_dev_s *dev, uint8_t reg, uint8_t *dat);
/**
 * @brief 从 ICM20789 连续读取多个寄存器
 * @param[in]  dev  HAL 设备指针
 * @param[in]  reg  起始寄存器地址
 * @param[out] buff 读取数据缓冲区
 * @param[in]  num  要读取的字节数
 */
static void icm20789_read_multi(struct hal_dev_s *dev, uint8_t reg, uint8_t *buff, uint8_t num);
/**
 * @brief 微秒级延时（软件延时循环）
 * @param[in] ms 延时计数
 */
static void icm20789_delay_us(uint32_t ms);
/**
 * @brief 初始化 ICM20789 传感器
 * @param[in] dev HAL 设备指针
 * @return 0 成功, -1 失败
 */
static int icm20789_init(struct hal_dev_s *dev);
/**
 * @brief 打开 ICM20789 设备
 * @param[in] dev   HAL 设备指针
 * @param[in] oflag 打开标志
 * @return 0 成功
 */
static int icm20789_open(struct hal_dev_s *dev, uint16_t oflag);
/**
 * @brief 关闭 ICM20789 设备
 * @param[in] dev HAL 设备指针
 * @return 0 成功
 */
static int icm20789_close(struct hal_dev_s *dev);
/**
 * @brief 读取 ICM20789 传感器数据
 * @param[in]  dev    HAL 设备指针
 * @param[out] buffer 数据缓冲区
 * @param[in]  size   缓冲区大小
 * @param[in]  pos    读取位置
 * @return size
 */
static int icm20789_read(struct hal_dev_s *dev, void *buffer, int size, int pos);
/**
 * @brief 写 ICM20789 设备
 * @param[in] dev    HAL 设备指针
 * @param[in] buffer 写入数据指针
 * @param[in] size   数据大小
 * @param[in] pos    写入位置
 * @return size
 */
static int icm20789_write(struct hal_dev_s *dev, const void *buffer, int size, int pos);
/**
 * @brief ICM20789 设备 IO 控制
 * @param[in] dev  HAL 设备指针
 * @param[in] cmd  控制命令
 * @param[in] args 命令参数
 * @return 0
 */
static int icm20789_ioctl(struct hal_dev_s *dev, uint8_t cmd, void *args);
/**
 * @brief 注册 ICM20789 SPI 设备
 * @return 0 成功
 */
int icm20789_register(void);

static void icm20789_write_reg(struct hal_dev_s *dev, uint8_t reg, uint8_t dat)
{
    struct hal_spi_msg_s msg;
    uint8_t send_buffer[2];
    uint8_t recv_buffer[2];

    msg.recv_buffer = recv_buffer;
    msg.send_buffer = send_buffer;
    msg.length      = 2U;
    msg.cs_release  = 1U;
    msg.cs_take     = 1U;

    send_buffer[0] = reg;
    send_buffer[1] = dat;

    (void)hal_spi_transfer(dev, &msg);
}

/**
 * @brief 从 ICM20789 寄存器读取一个字节
 * @param[in]  dev HAL 设备指针
 * @param[in]  reg 寄存器地址
 * @param[out] dat 读取的数据缓冲区
 */
static void icm20789_read_reg(struct hal_dev_s *dev, uint8_t reg, uint8_t *dat)
{
    struct hal_spi_msg_s msg;
    uint8_t send_buffer[2];
    uint8_t recv_buffer[2];

    msg.recv_buffer = recv_buffer;
    msg.send_buffer = send_buffer;
    msg.length      = 2U;
    msg.cs_release  = 1U;
    msg.cs_take     = 1U;

    send_buffer[0] = (uint8_t)(0x80U | reg);
    send_buffer[1] = 0x00U;
    recv_buffer[0] = 0x00U;
    recv_buffer[1] = 0x00U;
    (void)hal_spi_transfer(dev, &msg);

    *dat = recv_buffer[1];
}

/**
 * @brief 从 ICM20789 连续读取多个寄存器
 * @param[in]  dev  HAL 设备指针
 * @param[in]  reg  起始寄存器地址
 * @param[out] buff 读取数据缓冲区
 * @param[in]  num  要读取的字节数
 */
static void icm20789_read_multi(struct hal_dev_s *dev, uint8_t reg, uint8_t *buff, uint8_t num)
{
    uint8_t cmd = (uint8_t)(0x80U | reg);
    struct hal_spi_msg_s msg;

    msg.recv_buffer = NULL;
    msg.send_buffer = &cmd;
    msg.length      = 1U;
    msg.cs_take     = 1U;
    msg.cs_release  = 0U;

    (void)hal_spi_transfer(dev, &msg);

    msg.recv_buffer = buff;
    msg.send_buffer = NULL;
    msg.length      = num;
    msg.cs_take     = 0U;
    msg.cs_release  = 1U;

    (void)hal_spi_transfer(dev, &msg);
}

/**
 * @brief 微秒级延时（软件延时循环）
 * @param[in] ms 延时计数
 */
static void icm20789_delay_us(uint32_t ms)
{
    volatile int i;
    volatile int j;

    for (i = (int)ms; i > 0; i--) {
        for (j = 20; j > 0; j--) {
        }
    }
}

/**
 * @brief ICM20789 IMU 配置结构体
 *
 * 存储加速度计和陀螺仪的量程及比例因子。
 */
struct icm20789_config_s {
    float acc_range;   /**< 加速度计量程 (G) */
    float gyro_range;  /**< 陀螺仪量程 (dps) */
    float acc_scale;   /**< 加速度计比例因子 */
    float gyro_scale;  /**< 陀螺仪比例因子 */
};

/**
 * @brief 初始化 ICM20789 传感器
 *
 * 配置 SPI 速度、校验芯片 ID、执行复位和信号路径复位、
 * 配置时钟源、采样率、陀螺仪和加速度计量程。
 * @param[in] dev HAL 设备指针
 * @return 0 成功, -1 失败
 */
static int icm20789_init(struct hal_dev_s *dev)
{
    int ret = -1;
    uint8_t reg_val = 0U;
#pragma cppcheck_suppress misra-c2012-11.5
    struct hal_spi_dev_s *spidev = (struct hal_spi_dev_s *)(void *)dev;

    spidev->cfg.speed = 8000000;
    (void)hal_spi_configure(dev, &spidev->cfg);
    icm20789_delay_us(50000U);
    icm20789_read_reg(dev, (uint8_t)ICM_WHO_AM_I, &reg_val);
    icm20789_delay_us(100U);
    icm20789_read_reg(dev, (uint8_t)ICM_WHO_AM_I, &reg_val);
    if (reg_val == (uint8_t)icm20789_WHO_AM_I_VALUE) {
        icm20789_write_reg(dev, (uint8_t)ICM_PWR_MGMT_1, (uint8_t)BITS_H_RESET);
        icm20789_delay_us(50000U);
        {
            uint8_t rst_mask = (uint8_t)((uint8_t)BIT_GYRO | (uint8_t)BIT_ACC | (uint8_t)BIT_TEMP);
            icm20789_write_reg(dev, (uint8_t)ICM_SIGNAL_PATH_RESET, rst_mask);
        }
        icm20789_delay_us(20000U);
        icm20789_write_reg(dev, (uint8_t)ICM_PWR_MGMT_1, (uint8_t)ICM_CLK_SEL_PLLGYROZ);
        icm20789_delay_us(1000U);
        icm20789_write_reg(dev, (uint8_t)ICM_USER_CTRL, (uint8_t)BIT_I2C_IF_DIS);
        icm20789_delay_us(1000U);
        icm20789_write_reg(dev, (uint8_t)ICM_PWR_MGMT_2, 0x00U);
        icm20789_delay_us(1000U);
        icm20789_write_reg(dev, (uint8_t)ICM_SMPLRT_DIV, 0x00U);
        icm20789_delay_us(1000U);
        icm20789_write_reg(dev, (uint8_t)ICM_GYRO_CONFIG, (uint8_t)BITS_FS_2000DPS);
        icm20789_delay_us(1000U);
        icm20789_write_reg(dev, (uint8_t)ICM_CONFIG, 0x03U);
        icm20789_delay_us(1000U);
        icm20789_write_reg(dev, (uint8_t)ICM_ACCEL_CONFIG, (uint8_t)BITS_FS_8G);
        icm20789_delay_us(1000U);
        icm20789_write_reg(dev, (uint8_t)ICM_ACCEL_CONFIG2, 0x04U);
        icm20789_delay_us(1000U);

        spidev->cfg.speed = 8000000;
        (void)hal_spi_configure(dev, &spidev->cfg);
        ret = 0;
    }
    return ret;
}

/**
 * @brief 打开 ICM20789 设备
 * @param[in] dev   HAL 设备指针
 * @param[in] oflag 打开标志
 * @return 0 成功
 */
static int icm20789_open(struct hal_dev_s *dev, uint16_t oflag)
{
    (void)dev;
    (void)oflag;
    return 0;
}

/**
 * @brief 关闭 ICM20789 设备
 * @param[in] dev HAL 设备指针
 * @return 0 成功
 */
static int icm20789_close(struct hal_dev_s *dev)
{
    (void)dev;
    return 0;
}

/**
 * @brief 读取 ICM20789 传感器的加速度、陀螺仪和温度数据
 *
 * 通过多字节读取一次性获取 14 字节原始数据，
 * 转换为物理单位后填入 IMU 报告结构体。
 * @param[in]  dev    HAL 设备指针
 * @param[out] buffer IMU 报告缓冲区
 * @param[in]  size   缓冲区大小
 * @param[in]  pos    读取位置（未使用）
 * @return size（全部读取）
 */
static int icm20789_read(struct hal_dev_s *dev, void *buffer, int size, int pos)
{
    int i = 0;
    uint8_t buff[14];
    int16_t acc[3];
    int16_t temp;
    int16_t gyro[3];
    void *vbuf = buffer;
#pragma cppcheck_suppress misra-c2012-11.5
    struct imu_report_s *imu = (struct imu_report_s *)vbuf;
    void *pdata = dev->priv_data;
#pragma cppcheck_suppress misra-c2012-11.5
    struct icm20789_config_s *config = (struct icm20789_config_s *)pdata;
    int32_t ssize = (int32_t)sizeof(struct imu_report_s);
    int read_num = (int)((int32_t)size / ssize);

    (void)pos;

    for (i = 0; i < read_num; i++) {
        icm20789_read_multi(dev, (uint8_t)ICM_ACCEL_XOUT_H, buff, (uint8_t)14U);
        { uint16_t tmp = ((uint16_t)buff[0] << 8U) | (uint16_t)buff[1]; acc[0] = (int16_t)(int32_t)tmp; }
        { uint16_t tmp = ((uint16_t)buff[2] << 8U) | (uint16_t)buff[3]; acc[1] = (int16_t)(int32_t)tmp; }
        { uint16_t tmp = ((uint16_t)buff[4] << 8U) | (uint16_t)buff[5]; acc[2] = (int16_t)(int32_t)tmp; }
        { uint16_t tmp = ((uint16_t)buff[6] << 8U) | (uint16_t)buff[7]; temp = (int16_t)(int32_t)tmp; }
        { uint16_t tmp = ((uint16_t)buff[8] << 8U) | (uint16_t)buff[9]; gyro[0] = (int16_t)(int32_t)tmp; }
        { uint16_t tmp = ((uint16_t)buff[10] << 8U) | (uint16_t)buff[11]; gyro[1] = (int16_t)(int32_t)tmp; }
        { uint16_t tmp = ((uint16_t)buff[12] << 8U) | (uint16_t)buff[13]; gyro[2] = (int16_t)(int32_t)tmp; }

        imu->acc.data[0] = (float)acc[0] * config->acc_scale;
        imu->acc.data[1] = (float)acc[1] * config->acc_scale;
        imu->acc.data[2] = (float)acc[2] * config->acc_scale;

        imu->gyro.data[0] = (float)gyro[0] * config->gyro_scale;
        imu->gyro.data[1] = (float)gyro[1] * config->gyro_scale;
        imu->gyro.data[2] = (float)gyro[2] * config->gyro_scale;

        imu->acc.temperature = 36.53f + (float)temp / 340.0f;
        imu->gyro.temperature = imu->acc.temperature;

        imu++;
    }

    return size;
}

/**
 * @brief 写 ICM20789 设备
 * @param[in] dev    HAL 设备指针
 * @param[in] buffer 写入数据指针
 * @param[in] size   数据大小
 * @param[in] pos    写入位置（未使用）
 * @return size
 */
static int icm20789_write(struct hal_dev_s *dev, const void *buffer, int size, int pos)
{
    (void)dev;
    (void)buffer;
    (void)pos;
    return size;
}

/**
 * @brief ICM20789 设备 IO 控制
 * @param[in] dev  HAL 设备指针
 * @param[in] cmd  控制命令
 * @param[in] args 命令参数
 * @return 0
 */
static int icm20789_ioctl(struct hal_dev_s *dev, uint8_t cmd, void *args)
{
    (void)dev;
    (void)cmd;
    (void)args;
    return 0;
}

#pragma cppcheck_suppress misra-c2012-8.4
static struct hal_spi_dev_s icm20789_spi;
#pragma cppcheck_suppress misra-c2012-8.4
static struct icm20789_config_s icm20789_config;

/**
 * @brief 注册 ICM20789 SPI 设备
 *
 * 初始化 SPI 总线配置和 IMU 量程比例因子，
 * 然后通过 HAL SPI 框架注册设备。
 * @return 0 成功, -1 失败
 */
#pragma cppcheck_suppress misra-c2012-8.7
int icm20789_register(void)
{
    int ret = -1;

    icm20789_spi.port = 0U;
    icm20789_spi.cfg.speed = 8000000;
    icm20789_spi.cfg.mode = (int)(HAL_SPI_MODE_3 | HAL_SPI_MSB);
    icm20789_spi.cfg.width = 8;
    icm20789_spi.cs_id = 1U;

    icm20789_spi.dev.init = icm20789_init;
    icm20789_spi.dev.open = icm20789_open;
    icm20789_spi.dev.close = icm20789_close;
    icm20789_spi.dev.read = icm20789_read;
    icm20789_spi.dev.write = icm20789_write;
    icm20789_spi.dev.ioctl = icm20789_ioctl;

    icm20789_config.acc_range = 8.0f;
    icm20789_config.gyro_range = 2000.0f;
    icm20789_config.acc_scale = (float)(icm20789_config.acc_range * 9.8f / 32767.0f);
    icm20789_config.gyro_scale = (float)(icm20789_config.gyro_range / 57.3f / 32767.0f);
    icm20789_spi.dev.priv_data = &icm20789_config;

#pragma cppcheck_suppress misra-c2012-8.9, misra-c2012-17.3, misra-config
    if (hal_spi_device_register(&icm20789_spi, "icm20789", (int)((int)HAL_O_RDWR | (int)HAL_DEV_STANDALONE)) == 0) {
        ret = 0;
    }
    return ret;
}
