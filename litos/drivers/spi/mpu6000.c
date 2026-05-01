/**
 * @file mpu6000.c
 * @brief MPU-6000 SPI 六轴 IMU 传感器驱动
 * @author litos
 * @date 2021
 *
 * ChangeLog:
 * - 2021: Initial version
 *
 * 本驱动通过 SPI 接口与 InvenSense MPU-6000 IMU 通信，
 * 配置加速度计和陀螺仪的量程，读取 6 轴数据和温度数据。
 */

#include "spi.h"
#include "device_types.h"
#include "stm32f4xx.h"

/**
 * @defgroup MPU6000_Registers MPU6000 Register Addresses
 * @brief MPU-6000 寄存器地址定义
 * @{
 */
/* Register addresses */
enum {
    MPU_RA_XG_OFFS_TC        = 0x00U,  /*[7] PWR_MODE, [6:1] XG_OFFS_TC, [0] OTP_BNK_VLD*/
    MPU_RA_YG_OFFS_TC        = 0x01U,  /*[7] PWR_MODE, [6:1] YG_OFFS_TC, [0] OTP_BNK_VLD*/
    MPU_RA_ZG_OFFS_TC        = 0x02U,  /*[7] PWR_MODE, [6:1] ZG_OFFS_TC, [0] OTP_BNK_VLD*/
    MPU_RA_X_FINE_GAIN       = 0x03U,  /*[7:0] X_FINE_GAIN*/
    MPU_RA_Y_FINE_GAIN       = 0x04U,  /*[7:0] Y_FINE_GAIN*/
    MPU_RA_Z_FINE_GAIN       = 0x05U,  /*[7:0] Z_FINE_GAIN*/
    MPU_RA_XA_OFFS_H         = 0x06U,  /*[15:0] XA_OFFS*/
    MPU_RA_XA_OFFS_L_TC      = 0x07U,
    MPU_RA_YA_OFFS_H         = 0x08U,  /*[15:0] YA_OFFS*/
    MPU_RA_YA_OFFS_L_TC      = 0x09U,
    MPU_RA_ZA_OFFS_H         = 0x0AU,  /*[15:0] ZA_OFFS*/
    MPU_RA_ZA_OFFS_L_TC      = 0x0BU,
    MPU_RA_PRODUCT_ID        = 0x0CU,  /* Product ID Register*/
    MPU_RA_XG_OFFS_USRH      = 0x13U,  /*[15:0] XG_OFFS_USR*/
    MPU_RA_XG_OFFS_USRL      = 0x14U,
    MPU_RA_YG_OFFS_USRH      = 0x15U,  /*[15:0] YG_OFFS_USR*/
    MPU_RA_YG_OFFS_USRL      = 0x16U,
    MPU_RA_ZG_OFFS_USRH      = 0x17U,  /*[15:0] ZG_OFFS_USR*/
    MPU_RA_ZG_OFFS_USRL      = 0x18U,
    MPU_RA_SMPLRT_DIV        = 0x19U,
    MPU_RA_CONFIG            = 0x1AU,
    MPU_RA_GYRO_CONFIG       = 0x1BU,
    MPU_RA_ACCEL_CONFIG      = 0x1CU,
    MPU_RA_FF_THR            = 0x1DU,
    MPU_RA_FF_DUR            = 0x1EU,
    MPU_RA_MOT_THR           = 0x1FU,
    MPU_RA_MOT_DUR           = 0x20U,
    MPU_RA_ZRMOT_THR         = 0x21U,
    MPU_RA_ZRMOT_DUR         = 0x22U,
    MPU_RA_FIFO_EN           = 0x23U,
    MPU_RA_I2C_MST_CTRL      = 0x24U,
    MPU_RA_I2C_SLV0_ADDR     = 0x25U,
    MPU_RA_I2C_SLV0_REG      = 0x26U,
    MPU_RA_I2C_SLV0_CTRL     = 0x27U,
    MPU_RA_I2C_SLV1_ADDR     = 0x28U,
    MPU_RA_I2C_SLV1_REG      = 0x29U,
    MPU_RA_I2C_SLV1_CTRL     = 0x2AU,
    MPU_RA_I2C_SLV2_ADDR     = 0x2BU,
    MPU_RA_I2C_SLV2_REG      = 0x2CU,
    MPU_RA_I2C_SLV2_CTRL     = 0x2DU,
    MPU_RA_I2C_SLV3_ADDR     = 0x2EU,
    MPU_RA_I2C_SLV3_REG      = 0x2FU,
    MPU_RA_I2C_SLV3_CTRL     = 0x30U,
    MPU_RA_I2C_SLV4_ADDR     = 0x31U,
    MPU_RA_I2C_SLV4_REG      = 0x32U,
    MPU_RA_I2C_SLV4_DO       = 0x33U,
    MPU_RA_I2C_SLV4_CTRL     = 0x34U,
    MPU_RA_I2C_SLV4_DI       = 0x35U,
    MPU_RA_I2C_MST_STATUS    = 0x36U,
    MPU_RA_INT_PIN_CFG       = 0x37U,
    MPU_RA_INT_ENABLE        = 0x38U,
    MPU_RA_DMP_INT_STATUS    = 0x39U,
    MPU_RA_INT_STATUS        = 0x3AU,
    MPU_RA_ACCEL_XOUT_H      = 0x3BU,
    MPU_RA_ACCEL_XOUT_L      = 0x3CU,
    MPU_RA_ACCEL_YOUT_H      = 0x3DU,
    MPU_RA_ACCEL_YOUT_L      = 0x3EU,
    MPU_RA_ACCEL_ZOUT_H      = 0x3FU,
    MPU_RA_ACCEL_ZOUT_L      = 0x40U,
    MPU_RA_TEMP_OUT_H        = 0x41U,
    MPU_RA_TEMP_OUT_L        = 0x42U,
    MPU_RA_GYRO_XOUT_H       = 0x43U,
    MPU_RA_GYRO_XOUT_L       = 0x44U,
    MPU_RA_GYRO_YOUT_H       = 0x45U,
    MPU_RA_GYRO_YOUT_L       = 0x46U,
    MPU_RA_GYRO_ZOUT_H       = 0x47U,
    MPU_RA_GYRO_ZOUT_L       = 0x48U,
    MPU_RA_EXT_SENS_DATA_00  = 0x49U,
    MPU_RA_MOT_DETECT_STATUS = 0x61U,
    MPU_RA_I2C_SLV0_DO       = 0x63U,
    MPU_RA_I2C_SLV1_DO       = 0x64U,
    MPU_RA_I2C_SLV2_DO       = 0x65U,
    MPU_RA_I2C_SLV3_DO       = 0x66U,
    MPU_RA_I2C_MST_DELAY_CTRL = 0x67U,
    MPU_RA_SIGNAL_PATH_RESET = 0x68U,
    MPU_RA_MOT_DETECT_CTRL   = 0x69U,
    MPU_RA_USER_CTRL         = 0x6AU,
    MPU_RA_PWR_MGMT_1        = 0x6BU,
    MPU_RA_PWR_MGMT_2        = 0x6CU,
    MPU_RA_BANK_SEL          = 0x6DU,
    MPU_RA_MEM_START_ADDR    = 0x6EU,
    MPU_RA_MEM_R_W           = 0x6FU,
    MPU_RA_DMP_CFG_1         = 0x70U,
    MPU_RA_DMP_CFG_2         = 0x71U,
    MPU_RA_FIFO_COUNTH       = 0x72U,
    MPU_RA_FIFO_COUNTL       = 0x73U,
    MPU_RA_FIFO_R_W          = 0x74U,
    MPU_RA_WHO_AM_I          = 0x75U
};
/** @} */

/**
 * @defgroup MPU6000_WHOAMI MPU6000 WHOAMI Values
 * @brief 芯片 ID 定义
 * @{
 */


enum {
    MPU6000_WHO_AM_I_VALUE   = 0x68U,
    MPU6000A_WHO_AM_I_VALUE  = 0x98U
};
/** @} */

/**
 * @defgroup MPU6000_BitMasks MPU6000 Bit Masks
 * @brief 寄存器位掩码定义
 * @{
 */
/* Bit masks */
enum {
    BIT_SLEEP                  = 0x40U,
    BIT_H_RESET                = 0x80U,
    BITS_CLKSEL                = 0x07U,
    MPU_CLK_SEL_PLLGYROX       = 0x01U,
    MPU_CLK_SEL_PLLGYROZ       = 0x03U,
    MPU_EXT_SYNC_GYROX         = 0x02U,
    BITS_FS_250DPS             = 0x00U,
    BITS_FS_500DPS             = 0x08U,
    BITS_FS_1000DPS            = 0x10U,
    BITS_FS_2000DPS            = 0x18U,
    BITS_FS_2G                 = 0x00U,
    BITS_FS_4G                 = 0x08U,
    BITS_FS_8G                 = 0x10U,
    BITS_FS_16G                = 0x18U,
    BITS_FS_MASK               = 0x18U,
    BITS_DLPF_CFG_256HZ        = 0x00U,
    BITS_DLPF_CFG_188HZ        = 0x01U,
    BITS_DLPF_CFG_98HZ         = 0x02U,
    BITS_DLPF_CFG_42HZ         = 0x03U,
    BITS_DLPF_CFG_20HZ         = 0x04U,
    BITS_DLPF_CFG_10HZ         = 0x05U,
    BITS_DLPF_CFG_5HZ          = 0x06U,
    BITS_DLPF_CFG_2100HZ_NOLPF = 0x07U,
    BITS_DLPF_CFG_MASK         = 0x07U,
    BIT_INT_ANYRD_2CLEAR       = 0x10U,
    BIT_RAW_RDY_EN             = 0x01U,
    BIT_I2C_IF_DIS             = 0x10U,
    BIT_INT_STATUS_DATA        = 0x01U,
    BIT_GYRO                   = 3U,
    BIT_ACC                    = 2U,
    BIT_TEMP                   = 1U
};
/** @} */


/* Forward declarations */
/**
 * @brief 向 MPU-6000 寄存器写入一个字节
 * @param[in] dev LT 设备指针
 * @param[in] reg 寄存器地址
 * @param[in] dat 要写入的数据
 */
static void mpu6000_write_reg(struct lt_dev_s *dev, uint8_t reg, uint8_t dat);
/**
 * @brief 从 MPU-6000 寄存器读取一个字节
 * @param[in]  dev LT 设备指针
 * @param[in]  reg 寄存器地址
 * @param[out] dat 读取的数据缓冲区
 */
static void mpu6000_read_reg(struct lt_dev_s *dev, uint8_t reg, uint8_t *dat);
/**
 * @brief 从 MPU-6000 连续读取多个寄存器
 * @param[in]  dev  LT 设备指针
 * @param[in]  reg  起始寄存器地址
 * @param[out] buff 读取数据缓冲区
 * @param[in]  num  要读取的字节数
 */
static void mpu6000_read_multi(struct lt_dev_s *dev, uint8_t reg, uint8_t *buff, uint8_t num);
/**
 * @brief 微秒级延时（软件延时循环）
 * @param[in] ms 延时计数
 */
static void mpu6000_delay_us(uint32_t ms);
/**
 * @brief 初始化 MPU-6000 传感器
 * @param[in] dev LT 设备指针
 * @return 0 成功, -1 失败
 */
static int mpu6000_init(struct lt_dev_s *dev);
/**
 * @brief 打开 MPU-6000 设备
 * @param[in] dev   LT 设备指针
 * @param[in] oflag 打开标志
 * @return 0 成功
 */
static int mpu6000_open(struct lt_dev_s *dev, uint16_t oflag);
/**
 * @brief 关闭 MPU-6000 设备
 * @param[in] dev LT 设备指针
 * @return 0 成功
 */
static int mpu6000_close(struct lt_dev_s *dev);
/**
 * @brief 读取 MPU-6000 传感器数据
 * @param[in]  dev    LT 设备指针
 * @param[out] buffer 数据缓冲区（imu_report_s）
 * @param[in]  size   缓冲区大小
 * @param[in]  pos    读取位置（未使用）
 * @return size
 */
static int mpu6000_read(struct lt_dev_s *dev, void *buffer, int size, int pos);
/**
 * @brief 注册 MPU-6000 SPI 设备
 */
/**
 * @brief 注册 MPU-6000 SPI 设备
 *
 * 初始化 SPI 总线配置（端口 0, CS=1, 速率 10MHz, SPI 模式 3），
 * 设置加速度计量程 8G、陀螺仪量程 2000dps，
 * 然后注册到设备管理框架。
 */
void mpu6000_register(void);

/**
 * @brief 向 MPU-6000 寄存器写入一个字节
 * @param[in] dev LT 设备指针
 * @param[in] reg 寄存器地址
 * @param[in] dat 要写入的数据
 */
static void mpu6000_write_reg(struct lt_dev_s *dev, uint8_t reg, uint8_t dat)
{
    struct lt_spi_msg_s msg;
    uint8_t send_buffer[2];
    uint8_t recv_buffer[2];

    msg.recv_buffer = recv_buffer;
    msg.send_buffer = send_buffer;
    msg.length      = 2U;
    msg.cs_release  = 1U;
    msg.cs_take     = 1U;

    send_buffer[0] = reg;
    send_buffer[1] = dat;

    (void)spi_transfer(dev, &msg);
}

/**
 * @brief 从 MPU-6000 寄存器读取一个字节
 * @param[in]  dev LT 设备指针
 * @param[in]  reg 寄存器地址
 * @param[out] dat 读取的数据缓冲区
 */
static void mpu6000_read_reg(struct lt_dev_s *dev, uint8_t reg, uint8_t *dat)
{
    struct lt_spi_msg_s msg;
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
    (void)spi_transfer(dev, &msg);

    *dat = recv_buffer[1];
}

/**
 * @brief 从 MPU-6000 连续读取多个寄存器
 * @param[in]  dev  LT 设备指针
 * @param[in]  reg  起始寄存器地址
 * @param[out] buff 读取数据缓冲区
 * @param[in]  num  要读取的字节数
 */
static void mpu6000_read_multi(struct lt_dev_s *dev, uint8_t reg, uint8_t *buff, uint8_t num)
{
    uint8_t cmd = (uint8_t)(0x80U | reg);
    struct lt_spi_msg_s msg;

    msg.recv_buffer = NULL;
    msg.send_buffer = &cmd;
    msg.length      = 1U;
    msg.cs_take     = 1U;
    msg.cs_release  = 0U;

    (void)spi_transfer(dev, &msg);

    msg.recv_buffer = buff;
    msg.send_buffer = NULL;
    msg.length      = num;
    msg.cs_take     = 0U;
    msg.cs_release  = 1U;

    (void)spi_transfer(dev, &msg);
}

/**
 * @brief 微秒级延时（软件延时循环）
 * @param[in] ms 延时计数
 */
static void mpu6000_delay_us(uint32_t ms)
{
    volatile int i;
    volatile int j;

    for (i = (int)ms; i > 0; i--) {
        for (j = 20; j > 0; j--) {
        }
    }
}

/**
 * @brief MPU-6000 IMU 配置结构体
 *
 * 存储加速度计和陀螺仪的量程及比例因子。
 */
struct mpu6000_config_s {
    float acc_range;   /**< 加速度计量程 (G) */
    float gyro_range;  /**< 陀螺仪量程 (dps) */
    float acc_scale;   /**< 加速度计比例因子 */
    float gyro_scale;  /**< 陀螺仪比例因子 */
};

/**
 * @brief 初始化 MPU-6000 传感器
 *
 * 执行复位、校验芯片 ID、配置时钟源、I2C 接口禁用、
 * 采样率、陀螺仪和加速度计量程。
 * @param[in] dev LT 设备指针
 * @return 0 成功, -1 失败
 */
static int mpu6000_init(struct lt_dev_s *dev)
{
    int ret = -1;
    uint8_t reg_val = 0U;
#pragma cppcheck_suppress misra-c2012-11.5
    struct lt_spi_dev_s *spidev = (struct lt_spi_dev_s *)(void *)dev;

    spidev->cfg.speed = 1000000;
    (void)spi_configure(dev, &spidev->cfg);

    mpu6000_read_reg(dev, (uint8_t)MPU_RA_WHO_AM_I, &reg_val);

    if (reg_val == (uint8_t)MPU6000_WHO_AM_I_VALUE) {
        /* Device Reset */
        mpu6000_write_reg(dev, (uint8_t)MPU_RA_PWR_MGMT_1, (uint8_t)BIT_H_RESET);
        mpu6000_delay_us(15000U);

        {
            uint8_t rst_mask = (uint8_t)((uint8_t)BIT_GYRO | (uint8_t)BIT_ACC | (uint8_t)BIT_TEMP);
            mpu6000_write_reg(dev, (uint8_t)MPU_RA_SIGNAL_PATH_RESET, rst_mask);
        }
        mpu6000_delay_us(15000U);
        /* Clock Source PPL with Z axis gyro reference */
        mpu6000_write_reg(dev, (uint8_t)MPU_RA_PWR_MGMT_1, (uint8_t)MPU_CLK_SEL_PLLGYROZ);
        mpu6000_delay_us(15U);
        /* Disable Primary I2C Interface */
        mpu6000_write_reg(dev, (uint8_t)MPU_RA_USER_CTRL, (uint8_t)BIT_I2C_IF_DIS);
        mpu6000_delay_us(15U);
        mpu6000_write_reg(dev, (uint8_t)MPU_RA_PWR_MGMT_2, 0x00U);
        mpu6000_delay_us(15U);
        mpu6000_write_reg(dev, (uint8_t)MPU_RA_SMPLRT_DIV, 0x00U);
        mpu6000_delay_us(15U);
        /* Gyro +/- 2000 DPS Full Scale */
        mpu6000_write_reg(dev, (uint8_t)MPU_RA_GYRO_CONFIG, (uint8_t)BITS_FS_2000DPS);
        mpu6000_delay_us(15U);
        /* Accel +/- 8 G Full Scale */
        mpu6000_write_reg(dev, (uint8_t)MPU_RA_ACCEL_CONFIG, (uint8_t)BITS_FS_8G);
        mpu6000_delay_us(15U);

        spidev->cfg.speed = 10000000;
        (void)spi_configure(dev, &spidev->cfg);
        ret = 0;
    }
    return ret;
}

/**
 * @brief 打开 MPU-6000 设备
 * @param[in] dev   LT 设备指针
 * @param[in] oflag 打开标志
 * @return 0 成功
 */
static int mpu6000_open(struct lt_dev_s *dev, uint16_t oflag)
{
    (void)dev;
    (void)oflag;
    return 0;
}

/**
 * @brief 关闭 MPU-6000 设备
 *
 * 可在此处进入睡眠模式以节省功耗。
 * @param[in] dev LT 设备指针
 * @return 0 成功
 */
static int mpu6000_close(struct lt_dev_s *dev)
{
    /* we can sleep mpu6000 here for saving power */
    (void)dev;
    return 0;
}

/**
 * @brief 读取 MPU-6000 传感器的加速度、陀螺仪和温度数据
 *
 * 通过多字节读取一次性获取 14 字节原始数据，
 * 转换为物理单位后填入 IMU 报告结构体。
 * @param[in]  dev    LT 设备指针
 * @param[out] buffer IMU 报告缓冲区
 * @param[in]  size   缓冲区大小
 * @param[in]  pos    读取位置（未使用）
 * @return size（全部读取）
 */
static int mpu6000_read(struct lt_dev_s *dev, void *buffer, int size, int pos)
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
    struct mpu6000_config_s *config = (struct mpu6000_config_s *)pdata;
    int read_num = (int)((int32_t)size / (int32_t)sizeof(struct imu_report_s));

    (void)pos;

    for (i = 0; i < read_num; i++) {
        mpu6000_read_multi(dev, (uint8_t)MPU_RA_ACCEL_XOUT_H, buff, (uint8_t)14U);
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

#pragma cppcheck_suppress misra-c2012-8.4
static struct lt_spi_dev_s       mpu6000_spi;
#pragma cppcheck_suppress misra-c2012-8.4
static struct mpu6000_config_s   mpu6000_config;

#pragma cppcheck_suppress misra-c2012-8.7
void mpu6000_register(void)
{
    mpu6000_spi.port = 0U;
    mpu6000_spi.cs_id = 1U;
    mpu6000_spi.cfg.speed = 10000000;
    mpu6000_spi.cfg.mode = (int)((int)LT_SPI_MODE_3 | (int)LT_SPI_MSB);
    mpu6000_spi.cfg.width = 8;

    mpu6000_spi.dev.init = mpu6000_init;
    mpu6000_spi.dev.open = mpu6000_open;
    mpu6000_spi.dev.close = mpu6000_close;
    mpu6000_spi.dev.read = mpu6000_read;

    mpu6000_config.acc_range = 8.0f;     /* G */
    mpu6000_config.gyro_range = 2000.0f; /* d/s */
    mpu6000_config.acc_scale = (float)(mpu6000_config.acc_range * 9.8f / 32767.0f);
    mpu6000_config.gyro_scale = mpu6000_config.gyro_range / 57.3f / 32767.0f;
    mpu6000_spi.dev.priv_data = &mpu6000_config;

    (void)spi_device_register(&mpu6000_spi, "imu0", O_RDONLY | LT_DEVICE_FLAG_STANDALONE);
}
