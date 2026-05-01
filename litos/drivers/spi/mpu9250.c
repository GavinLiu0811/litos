/**
 * @file mpu9250.c
 * @brief MPU-9250/MPU-6500 + AK8963 SPI 九轴传感器驱动
 * @author litos
 * @date 2021
 *
 * ChangeLog:
 * - 2021: Initial version
 *
 * 本驱动通过 SPI 接口与 InvenSense MPU-9250 九轴传感器通信。
 * MPU-9250 内部集成了 MPU-6500 六轴 IMU 和 AK8963 三轴磁力计，
 * 磁力计通过 MPU-6500 的 I2C 主控制器访问。
 *
 * 支持功能：加速度计、陀螺仪、磁力计数据读取，
 * 自测试（SELFTEST），量程/滤波器配置，IOCTL 控制。
 */

#include <stdint.h>
#include <stdbool.h>
#include "hal_spi.h"
#include "hal_sensor.h"

/**
 * @defgroup MPU9250_Scale MPU9250 Scale Factors
 * @brief 比例因子常量
 * @{
 */
#pragma cppcheck_suppress misra-c2012-8.9
/* Scale factors */
static const float MPU6500_DEG_PER_LSB_250  = 0.0076295109483482f; /**< 陀螺仪 250dps 量程比例因子 (dps/LSB) */
#pragma cppcheck_suppress misra-c2012-8.9
static const float MPU6500_DEG_PER_LSB_500  = 0.0152587890625f; /**< 陀螺仪 500dps 量程比例因子 (dps/LSB) */
#pragma cppcheck_suppress misra-c2012-8.9
static const float MPU6500_DEG_PER_LSB_1000 = 0.030517578125f; /**< 陀螺仪 1000dps 量程比例因子 (dps/LSB) */
#pragma cppcheck_suppress misra-c2012-8.9
static const float MPU6500_DEG_PER_LSB_2000 = 0.06103515625f; /**< 陀螺仪 2000dps 量程比例因子 (dps/LSB) */
#pragma cppcheck_suppress misra-c2012-8.9
static const float MPU6500_G_PER_LSB_2      = 0.00006103515625f; /**< 加速度计 2G 量程比例因子 (G/LSB) */
#pragma cppcheck_suppress misra-c2012-8.9
static const float MPU6500_G_PER_LSB_4      = 0.0001220703125f; /**< 加速度计 4G 量程比例因子 (G/LSB) */
#pragma cppcheck_suppress misra-c2012-8.9
static const float MPU6500_G_PER_LSB_8      = 0.000244140625f; /**< 加速度计 8G 量程比例因子 (G/LSB) */
#pragma cppcheck_suppress misra-c2012-8.9
static const float MPU6500_G_PER_LSB_16     = 0.00048828125f; /**< 加速度计 16G 量程比例因子 (G/LSB) */
#pragma cppcheck_suppress misra-c2012-8.9
static const float AK8963_uT_PER_LSB_4900   = 0.15f; /**< AK8963 磁力计 4900uT 量程比例因子 (uT/LSB) */
/** @} */
/**
 * @defgroup MPU9250_ST MPU9250 Self-Test Limits
 * @brief 自测试范围限值
 * @{
 */
enum {
    MPU6500_ST_GYRO_LOW    = 10,   /**< 陀螺仪自测试下限 */
    MPU6500_ST_GYRO_HIGH   = 105,  /**< 陀螺仪自测试上限 */
    MPU6500_ST_ACCEL_LOW   = 300,  /**< 加速度计自测试下限 */
    MPU6500_ST_ACCEL_HIGH  = 950   /**< 加速度计自测试上限 */
};
/** @} */
/**
 * @defgroup MPU9250_ID MPU9250 Device Identifiers
 * @brief I2C 地址和芯片 ID
 * @{
 */
enum {
    MPU6500_I2C_ADDR  = 0xD0U, /**< MPU6500 I2C 地址 (7-bit shifted) */
    MPU6500_Device_ID = 0x71U  /**< MPU6500 WHO_AM_I 期望值 */
};
/** @} */
/**
 * @defgroup MPU6500_Registers MPU6500 Register Addresses
 * @brief MPU6500 寄存器地址定义
 * @{
 */
enum {
    MPU6500_SELF_TEST_XG       = 0x00U, /**< 陀螺仪 X 轴自测试 */
    MPU6500_SELF_TEST_YG       = 0x01U, /**< 陀螺仪 Y 轴自测试 */
    MPU6500_SELF_TEST_YG       = 0x01U,
    MPU6500_SELF_TEST_ZG       = 0x02U, /**< 陀螺仪 Z 轴自测试 */
    MPU6500_SELF_TEST_XA       = 0x0DU, /**< 加速度计 X 轴自测试 */
    MPU6500_SELF_TEST_YA       = 0x0EU, /**< 加速度计 Y 轴自测试 */
    MPU6500_SELF_TEST_ZA       = 0x0FU, /**< 加速度计 Z 轴自测试 */
    MPU6500_XG_OFFSET_H        = 0x13U,
    MPU6500_XG_OFFSET_L        = 0x14U,
    MPU6500_YG_OFFSET_H        = 0x15U,
    MPU6500_YG_OFFSET_L        = 0x16U,
    MPU6500_ZG_OFFSET_H        = 0x17U,
    MPU6500_ZG_OFFSET_L        = 0x18U,
    MPU6500_SMPLRT_DIV         = 0x19U, /**< 采样率分频器 */
    MPU6500_CONFIG             = 0x1AU, /**< 配置寄存器 */
    MPU6500_GYRO_CONFIG        = 0x1BU, /**< 陀螺仪配置寄存器 */
    MPU6500_ACCEL_CONFIG       = 0x1CU, /**< 加速度计配置寄存器 */
    MPU6500_ACCEL_CONFIG_2     = 0x1DU, /**< 加速度计配置寄存器 2 (DLPF) */
    MPU6500_LP_ACCEL_ODR       = 0x1EU,
    MPU6500_MOT_THR            = 0x1FU,
    MPU6500_FIFO_EN            = 0x23U,
    MPU6500_I2C_MST_CTRL       = 0x24U,
    MPU6500_I2C_SLV0_ADDR      = 0x25U,
    MPU6500_I2C_SLV0_REG       = 0x26U,
    MPU6500_I2C_SLV0_CTRL      = 0x27U,
    MPU6500_I2C_SLV1_ADDR      = 0x28U,
    MPU6500_I2C_SLV1_REG       = 0x29U,
    MPU6500_I2C_SLV1_CTRL      = 0x2AU,
    MPU6500_I2C_SLV2_ADDR      = 0x2BU,
    MPU6500_I2C_SLV2_REG       = 0x2CU,
    MPU6500_I2C_SLV2_CTRL      = 0x2DU,
    MPU6500_I2C_SLV3_ADDR      = 0x2EU,
    MPU6500_I2C_SLV3_REG       = 0x2FU,
    MPU6500_I2C_SLV3_CTRL      = 0x30U,
    MPU6500_I2C_SLV4_ADDR      = 0x31U,
    MPU6500_I2C_SLV4_REG       = 0x32U,
    MPU6500_I2C_SLV4_DO        = 0x33U,
    MPU6500_I2C_SLV4_CTRL      = 0x34U,
    MPU6500_I2C_SLV4_DI        = 0x35U,
    MPU6500_I2C_MST_STATUS     = 0x36U,
    MPU6500_INT_PIN_CFG        = 0x37U,
    MPU6500_INT_ENABLE         = 0x38U,
    MPU6500_INT_STATUS         = 0x3AU,
    MPU6500_ACCEL_XOUT_H       = 0x3BU,
    MPU6500_ACCEL_XOUT_L       = 0x3CU,
    MPU6500_ACCEL_YOUT_H       = 0x3DU,
    MPU6500_ACCEL_YOUT_L       = 0x3EU,
    MPU6500_ACCEL_ZOUT_H       = 0x3FU,
    MPU6500_ACCEL_ZOUT_L       = 0x40U,
    MPU6500_TEMP_OUT_H         = 0x41U,
    MPU6500_TEMP_OUT_L         = 0x42U,
    MPU6500_GYRO_XOUT_H        = 0x43U,
    MPU6500_GYRO_XOUT_L        = 0x44U,
    MPU6500_GYRO_YOUT_H        = 0x45U,
    MPU6500_GYRO_YOUT_L        = 0x46U,
    MPU6500_GYRO_ZOUT_H        = 0x47U,
    MPU6500_GYRO_ZOUT_L        = 0x48U,
    MPU6500_EXT_SENS_DATA_00   = 0x49U,
    MPU6500_EXT_SENS_DATA_01   = 0x4AU,
    MPU6500_EXT_SENS_DATA_02   = 0x4BU,
    MPU6500_EXT_SENS_DATA_03   = 0x4CU,
    MPU6500_EXT_SENS_DATA_04   = 0x4DU,
    MPU6500_EXT_SENS_DATA_05   = 0x4EU,
    MPU6500_EXT_SENS_DATA_06   = 0x4FU,
    MPU6500_EXT_SENS_DATA_07   = 0x50U,
    MPU6500_EXT_SENS_DATA_08   = 0x51U,
    MPU6500_EXT_SENS_DATA_09   = 0x52U,
    MPU6500_EXT_SENS_DATA_10   = 0x53U,
    MPU6500_EXT_SENS_DATA_11   = 0x54U,
    MPU6500_EXT_SENS_DATA_12   = 0x55U,
    MPU6500_EXT_SENS_DATA_13   = 0x56U,
    MPU6500_EXT_SENS_DATA_14   = 0x57U,
    MPU6500_EXT_SENS_DATA_15   = 0x58U,
    MPU6500_EXT_SENS_DATA_16   = 0x59U,
    MPU6500_EXT_SENS_DATA_17   = 0x5AU,
    MPU6500_EXT_SENS_DATA_18   = 0x5BU,
    MPU6500_EXT_SENS_DATA_19   = 0x5CU,
    MPU6500_EXT_SENS_DATA_20   = 0x5DU,
    MPU6500_EXT_SENS_DATA_21   = 0x5EU,
    MPU6500_EXT_SENS_DATA_22   = 0x5FU,
    MPU6500_EXT_SENS_DATA_23   = 0x60U,
    MPU6500_I2C_SLV0_DO        = 0x63U,
    MPU6500_I2C_SLV1_DO        = 0x64U,
    MPU6500_I2C_SLV2_DO        = 0x65U,
    MPU6500_I2C_SLV3_DO        = 0x66U,
    MPU6500_I2C_MST_DELAY_CTRL = 0x67U,
    MPU6500_SIGNAL_PATH_RESET  = 0x68U,
    MPU6500_MOT_DETECT_CTRL    = 0x69U,
    MPU6500_USER_CTRL          = 0x6AU, /**< 用户控制寄存器 */
    MPU6500_PWR_MGMT_1         = 0x6BU, /**< 电源管理寄存器 1 */
    MPU6500_PWR_MGMT_2         = 0x6CU, /**< 电源管理寄存器 2 */
    MPU6500_FIFO_COUNTH        = 0x72U,
    MPU6500_FIFO_COUNTL        = 0x73U,
    MPU6500_FIFO_R_W           = 0x74U,
    MPU6500_WHO_AM_I           = 0x75U, /**< WHO_AM_I 寄存器 */
    MPU6500_XA_OFFSET_H        = 0x77U,
    MPU6500_XA_OFFSET_L        = 0x78U,
    MPU6500_YA_OFFSET_H        = 0x7AU,
    MPU6500_YA_OFFSET_L        = 0x7BU,
    MPU6500_ZA_OFFSET_H        = 0x7DU,
    MPU6500_ZA_OFFSET_L        = 0x7EU   /**< Z 轴加速度偏移低字节 */
};
/** @} */
/**
 * @defgroup MPU6500_I2C_Flags MPU6500 I2C Master Flags
 * @brief I2C 主控制器标志位
 * @{
 */
enum {
    MPU6500_I2C_SLVx_EN    = 0x80U, /**< I2C Slave 使能位 */
    MPU6500_I2C_SLV4_DONE  = 0x40U, /**< I2C Slave4 传输完成标志 */
    MPU6500_I2C_SLV4_NACK  = 0x10U  /**< I2C Slave4 NACK 标志 */
};
/** @} */
/**
 * @defgroup AK8963 AK8963 Magnetometer Registers
 * @brief AK8963 磁力计寄存器地址和常量
 * @{
 */
enum {
    AK8963_I2C_ADDR = 0x0CU,  /**< AK8963 I2C 地址 */
    AK8963_Device_ID = 0x48U, /**< AK8963 WHO_AM_I 期望值 */
    AK8963_WIA      = 0x00U,
    AK8963_INFO     = 0x01U,
    AK8963_ST1      = 0x02U,
    AK8963_HXL      = 0x03U,
    AK8963_HXH      = 0x04U,
    AK8963_HYL      = 0x05U,
    AK8963_HYH      = 0x06U,
    AK8963_HZL      = 0x07U,
    AK8963_HZH      = 0x08U,
    AK8963_ST2      = 0x09U,
    AK8963_CNTL1    = 0x0AU,
    AK8963_CNTL2    = 0x0BU,
    AK8963_ASTC     = 0x0CU,
    AK8963_TS1      = 0x0DU,
    AK8963_TS2      = 0x0EU,
    AK8963_I2CDIS   = 0x0FU,
    AK8963_ASAX     = 0x10U,
    AK8963_ASAY     = 0x11U,
    AK8963_ASAZ     = 0x12U,
    AK8963_STATUS_DRDY = 0x01U,
    AK8963_STATUS_DOR  = 0x02U,
    AK8963_STATUS_HOFL = 0x08U /**< 数据溢出标志 */
};
/** @} */
/**
 * @defgroup MPU9250_CMD MPU9250 IOCTL Commands
 * @brief IOCTL 命令定义
 * @{
 */
enum {
    MPU9250_CMD_SET_ACCEL_RANGE = 0, /**< 设置加速度计量程 */
    MPU9250_CMD_SET_GYRO_RANGE  = 1,
    MPU9250_CMD_SET_ACCEL_DLPF  = 2,
    MPU9250_CMD_SET_GYRO_DLPF   = 3,
    MPU9250_CMD_GET_ACCEL_SCALE = 4,
    MPU9250_CMD_GET_GYRO_SCALE  = 5,
    MPU9250_CMD_GET_MAG_SCALE   = 6  /**< 获取磁力计比例因子 */
};
/** @} */

/**
 * @brief MPU9250 原始传感器数据报告结构体，包含加速度计、陀螺仪、磁力计和温度的原始 ADC 值。
 */
struct mpu9250_report {
    int16_t acc[3];   /**< 加速度计原始值 [X, Y, Z] */
    int16_t gyro[3];  /**< 陀螺仪原始值 [X, Y, Z] */
    int16_t mag[3];   /**< 磁力计原始值 [X, Y, Z] */
    int16_t temp;     /**< 温度原始值 */
};

/**
 * @brief MPU9250 IMU 配置结构体，存储加速度计、陀螺仪和磁力计的量程及比例因子。
 */
struct mpu6050_config_s {
    float acc_range;   /**< 加速度计量程 (G) */
    float gyro_range;  /**< 陀螺仪量程 (dps) */
    float acc_scale;   /**< 加速度计比例因子 */
    float gyro_scale;  /**< 陀螺仪比例因子 */
    float mag_range;   /**< 磁力计量程 (uT) */
    float mag_scale;   /**< 磁力计比例因子 */
};

static void mpu9250_delay_ms(uint32_t ms);
static void mpu9250_read_muhali(struct hal_dev_s *dev, uint8_t reg, uint8_t *buff, uint8_t num);
static float mpu9250_get_full_scale_gyro_DPL(struct hal_dev_s *dev);
static float mpu9250_get_full_scale_accel_GPL(struct hal_dev_s *dev);
static void mpu9250_ak8963_write_reg(struct hal_dev_s *dev, uint8_t reg, uint8_t wrdata);
static void mpu9250_ak8963_read_reg(struct hal_dev_s *dev, uint8_t reg, uint8_t *rddata);
static void mpu9250_ak8963_read_regs(struct hal_dev_s *dev, uint8_t readAddr, uint8_t *readData, uint8_t lens);
static void mpu9250_ak8963_get_adjustment(struct hal_dev_s *dev, int8_t *x, int8_t *y, int8_t *z);
static void mpu9250_ak8963_read_data(struct hal_dev_s *dev, int16_t *mx, int16_t *my, int16_t *mz);
static int mpu9250_ak8963_check(struct hal_dev_s *dev);
static uint8_t mpu9250_ak8963_selftest(struct hal_dev_s *dev);
static int mpu9250_selftest(struct hal_dev_s *dev);
static void mpu9250_set_gyro_dlpf_freq(struct hal_dev_s *dev, unsigned int freq);
static void mpu9250_set_accel_dlpf_freq(struct hal_dev_s *dev, unsigned int freq);
static void mpu9250_set_gyro_range(struct hal_dev_s *dev, unsigned int range);
static void mpu9250_set_accel_range(struct hal_dev_s *dev, unsigned int range);
static void mpu9250_measure(struct hal_dev_s *dev, struct mpu9250_report *dat);
static void mpu9250_ak8963_write_regs(struct hal_dev_s *dev, uint8_t writeAddr, uint8_t *writeData, uint8_t lens);
static uint8_t mpu9250_check(struct hal_dev_s *dev);
static bool mpu9250_evaluate_selftest_inline(float low, float high, float value);
static void mpu9250_write_reg(struct hal_dev_s *dev, uint8_t reg, uint8_t dat);
static void mpu9250_read_reg(struct hal_dev_s *dev, uint8_t reg, uint8_t *dat);
/**
 * @brief 注册 MPU9250 SPI 设备
 * @return hal_spi_device_register 的返回值
 */
static int mpu9250_register(void);

/**
 * @brief 向 MPU9250 寄存器写入一个字节
 * @param[in] dev HAL 设备指针
 * @param[in] reg 寄存器地址
 * @param[in] dat 要写入的数据
 */
static void mpu9250_write_reg(struct hal_dev_s *dev, uint8_t reg, uint8_t dat)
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
 * @brief 从 MPU9250 寄存器读取一个字节
 * @param[in]  dev HAL 设备指针
 * @param[in]  reg 寄存器地址
 * @param[out] dat 读取的数据缓冲区
 */
static void mpu9250_read_reg(struct hal_dev_s *dev, uint8_t reg, uint8_t *dat)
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

/* DEBUG_PRINT macro removed for MISRA compliance */

/**
 * @brief 毫秒级延时（软件延时循环）
 * @param[in] ms 延时毫秒数
 */
static void mpu9250_delay_ms(uint32_t ms)
{
    volatile int i;
    volatile int j;

    for (i = (int)ms; i > 0; i--) {
        for (j = 10000; j > 0; j--) {
        }
    }
}

/**
 * @brief 从 MPU9250 连续读取多个寄存器
 * @param[in]  dev HAL 设备指针
 * @param[in]  reg 起始寄存器地址
 * @param[out] buff 读取数据缓冲区
 * @param[in]  num 要读取的字节数
 */
static void mpu9250_read_muhali(struct hal_dev_s *dev, uint8_t reg, uint8_t *buff, uint8_t num)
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
 * @brief 获取当前陀螺仪满量程比例因子
 * @param[in] dev HAL 设备指针
 * @return 陀螺仪比例因子 (dps/LSB)
 */
static float mpu9250_get_full_scale_gyro_DPL(struct hal_dev_s *dev)
{
    uint8_t data;
    float range;

    mpu9250_read_reg(dev, (uint8_t)MPU6500_GYRO_CONFIG, &data);
    data = (uint8_t)(data >> 3U);
    switch (data) {
        case 0U:
            range = MPU6500_DEG_PER_LSB_250;
            break;
        case 1U:
            range = MPU6500_DEG_PER_LSB_500;
            break;
        case 2U:
            range = MPU6500_DEG_PER_LSB_1000;
            break;
        case 3U:
            range = MPU6500_DEG_PER_LSB_2000;
            break;
        default:
            range = MPU6500_DEG_PER_LSB_1000;
            break;
    }

    return range;
}

/**
 * @brief 获取当前加速度计满量程比例因子
 * @param[in] dev HAL 设备指针
 * @return 加速度计比例因子 (G/LSB)
 */
static float mpu9250_get_full_scale_accel_GPL(struct hal_dev_s *dev)
{
    uint8_t data;
    float range;

    mpu9250_read_reg(dev, (uint8_t)MPU6500_ACCEL_CONFIG, &data);
    data = (uint8_t)(data >> 3U);
    switch (data) {
        case 0U:
            range = MPU6500_G_PER_LSB_2;
            break;
        case 1U:
            range = MPU6500_G_PER_LSB_4;
            break;
        case 2U:
            range = MPU6500_G_PER_LSB_8;
            break;
        case 3U:
            range = MPU6500_G_PER_LSB_16;
            break;
        default:
            range = MPU6500_G_PER_LSB_8;
            break;
    }

    return range;
}

/**
 * @brief 通过 MPU6500 I2C Master 向 AK8963 寄存器写入一个字节
 * @param[in] dev    HAL 设备指针
 * @param[in] reg    AK8963 寄存器地址
 * @param[in] wrdata 要写入的数据
 */
static void mpu9250_ak8963_write_reg(struct hal_dev_s *dev, uint8_t reg, uint8_t wrdata)
{
    uint8_t status = 0U;
    uint32_t timeout = 10U;

    mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV4_ADDR, (uint8_t)AK8963_I2C_ADDR);
    mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV4_REG, reg);
    mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV4_DO, wrdata);
    mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV4_CTRL, (uint8_t)MPU6500_I2C_SLVx_EN);
    mpu9250_delay_ms(1U);

    do {
        mpu9250_read_reg(dev, (uint8_t)MPU6500_I2C_MST_STATUS, &status);
        mpu9250_delay_ms(1U);
    } while (((status & (uint8_t)MPU6500_I2C_SLV4_DONE) == 0U) && (timeout > 0U));

    mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV0_CTRL, 0x00U);
    (void)timeout;
}

/**
 * @brief 通过 MPU6500 I2C Master 向 AK8963 连续写入多个寄存器
 * @param[in] dev       HAL 设备指针
 * @param[in] writeAddr 起始寄存器地址
 * @param[in] writeData 写入数据缓冲区
 * @param[in] lens      要写入的字节数
 */
static void mpu9250_ak8963_write_regs(struct hal_dev_s *dev, uint8_t writeAddr, uint8_t *writeData, uint8_t lens)
{
    uint8_t i;
    uint8_t status = 0U;
    uint32_t timeout = 10U;

    (void)status;
    (void)timeout;

    mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV4_ADDR, (uint8_t)AK8963_I2C_ADDR);
    mpu9250_delay_ms(1U);
    for (i = 0U; i < lens; i++) {
        mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV4_REG, (uint8_t)(writeAddr + i));
        mpu9250_delay_ms(1U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV4_DO, writeData[i]);
        mpu9250_delay_ms(1U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV4_CTRL, (uint8_t)MPU6500_I2C_SLVx_EN);
        mpu9250_delay_ms(1U);

        timeout = 10U;
        do {
            mpu9250_read_reg(dev, (uint8_t)MPU6500_I2C_MST_STATUS, &status);
        } while (((status & (uint8_t)MPU6500_I2C_SLV4_DONE) == 0U) && (timeout > 0U));
    }
}

/**
 * @brief 通过 MPU6500 I2C Master 从 AK8963 寄存器读取一个字节
 * @param[in]  dev    HAL 设备指针
 * @param[in]  reg    AK8963 寄存器地址
 * @param[out] rddata 读取的数据缓冲区
 */
static void mpu9250_ak8963_read_reg(struct hal_dev_s *dev, uint8_t reg, uint8_t *rddata)
{
    uint8_t status = 0U;
    uint32_t timeout = 10U;

    (void)timeout;
    mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV4_ADDR, (uint8_t)(AK8963_I2C_ADDR | 0x80U));
    mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV4_REG, reg);
    mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV4_CTRL, (uint8_t)MPU6500_I2C_SLVx_EN);
    mpu9250_delay_ms(1U);

    do {
        mpu9250_read_reg(dev, (uint8_t)MPU6500_I2C_MST_STATUS, &status);
        mpu9250_delay_ms(1U);
    } while (((status & (uint8_t)MPU6500_I2C_SLV4_DONE) == 0U) && (timeout > 0U));

    mpu9250_read_reg(dev, (uint8_t)MPU6500_I2C_SLV4_DI, rddata);
}

/**
 * @brief 通过 MPU6500 I2C Master 从 AK8963 连续读取多个寄存器
 * @param[in]  dev      HAL 设备指针
 * @param[in]  readAddr 起始寄存器地址
 * @param[out] readData 读取数据缓冲区
 * @param[in]  lens     要读取的字节数
 */
static void mpu9250_ak8963_read_regs(struct hal_dev_s *dev, uint8_t readAddr, uint8_t *readData, uint8_t lens)
{
    uint8_t i;
    uint8_t status = 0U;
    uint32_t timeout = 10U;

    (void)timeout;

    mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV4_ADDR, (uint8_t)(AK8963_I2C_ADDR | 0x80U));
    mpu9250_delay_ms(1U);
    for (i = 0U; i < lens; i++) {
        mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV4_REG, (uint8_t)(readAddr + i));
        mpu9250_delay_ms(1U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV4_CTRL, (uint8_t)MPU6500_I2C_SLVx_EN);
        mpu9250_delay_ms(1U);
        timeout = 10U;
        do {
            mpu9250_read_reg(dev, (uint8_t)MPU6500_I2C_MST_STATUS, &status);
        } while (((status & (uint8_t)MPU6500_I2C_SLV4_DONE) == 0U) && (timeout > 0U));

        mpu9250_read_reg(dev, (uint8_t)MPU6500_I2C_SLV4_DI, &readData[i]);
        mpu9250_delay_ms(1U);
    }
}

/**
 * @brief 获取 AK8963 磁力计灵敏度调节值
 * @param[in]  dev HAL 设备指针
 * @param[out] x   X 轴调节值
 * @param[out] y   Y 轴调节值
 * @param[out] z   Z 轴调节值
 */
static void mpu9250_ak8963_get_adjustment(struct hal_dev_s *dev, int8_t *x, int8_t *y, int8_t *z)
{
    int8_t buff[3];

    mpu9250_ak8963_write_reg(dev, (uint8_t)AK8963_CNTL1, 0x0FU);

    mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV0_ADDR, (uint8_t)(AK8963_I2C_ADDR | 0x80U));
    mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV0_REG, (uint8_t)AK8963_ASAX);
    mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV0_CTRL, 0x83U);

    mpu9250_delay_ms(10U);
    mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV0_CTRL, 0x00U);

    mpu9250_read_muhali(dev, (uint8_t)MPU6500_FIFO_R_W, (uint8_t *)buff, 3U);
    *x = buff[0];
    *y = buff[1];
    *z = buff[2];

    mpu9250_ak8963_write_reg(dev, (uint8_t)AK8963_CNTL1, 0x00U);
}

/**
 * @brief 读取 AK8963 磁力计数据
 * @param[in]  dev HAL 设备指针
 * @param[out] mx  X 轴磁力计数据
 * @param[out] my  Y 轴磁力计数据
 * @param[out] mz  Z 轴磁力计数据
 */
static void mpu9250_ak8963_read_data(struct hal_dev_s *dev, int16_t *mx, int16_t *my, int16_t *mz)
{
    uint8_t buff[6];

    mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV0_ADDR, (uint8_t)(AK8963_I2C_ADDR | 0x80U));
    mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV0_REG, (uint8_t)AK8963_HXL);
    mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV0_CTRL, 0x86U);

    mpu9250_delay_ms(10U);
    mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV0_CTRL, 0x00U);

    mpu9250_read_muhali(dev, (uint8_t)MPU6500_FIFO_R_W, buff, 6U);
    { uint16_t tmp = ((uint16_t)(int8_t)buff[1] << 8U) | (uint16_t)buff[0]; *mx = (int16_t)(int32_t)tmp; }
    { uint16_t tmp = ((uint16_t)(int8_t)buff[3] << 8U) | (uint16_t)buff[2]; *my = (int16_t)(int32_t)tmp; }
    { uint16_t tmp = ((uint16_t)(int8_t)buff[5] << 8U) | (uint16_t)buff[4]; *mz = (int16_t)(int32_t)tmp; }
}

/**
 * @brief 检查 AK8963 磁力计是否存在
 * @param[in] dev HAL 设备指针
 * @return 0 成功, -1 失败
 */
static int mpu9250_ak8963_check(struct hal_dev_s *dev)
{
    int ret = 0;
    uint8_t aid = 0U;

    mpu9250_ak8963_read_reg(dev, (uint8_t)AK8963_WIA, &aid);
    if (aid != (uint8_t)AK8963_Device_ID) {
        ret = -1;
    }
    return ret;
}

/**
 * @brief AK8963 磁力计自测试
 * @param[in] dev HAL 设备指针
 * @return 0 通过, 1 失败
 */
static uint8_t mpu9250_ak8963_selftest(struct hal_dev_s *dev)
{
    int16_t smx;
    int16_t smy;
    int16_t smz;
    uint8_t ret = 0U;

    if (mpu9250_ak8963_check(dev) != 0) {
        ret = 1U;
    } else {
        mpu9250_ak8963_write_reg(dev, (uint8_t)AK8963_CNTL1, 0x00U);
        mpu9250_ak8963_write_reg(dev, (uint8_t)AK8963_ASTC, 0x40U);
        mpu9250_ak8963_write_reg(dev, (uint8_t)AK8963_CNTL1, 0x18U);

        mpu9250_delay_ms(100U);
        mpu9250_ak8963_read_data(dev, &smx, &smy, &smz);

        mpu9250_ak8963_write_reg(dev, (uint8_t)AK8963_ASTC, 0x00U);
        mpu9250_ak8963_write_reg(dev, (uint8_t)AK8963_CNTL1, 0x00U);

        if ((smx < -200) || (smx > 200)) {
            ret = 1U;
        }
        if ((smy < -200) || (smy > 200)) {
            ret = 1U;
        }
        if ((smz < -3200) || (smz > -800)) {
            ret = 1U;
        }
    }
    return ret;
}

/**
 * @brief 检查 MPU6500 芯片 ID
 * @param[in] dev HAL 设备指针
 * @return 0 匹配, 1 不匹配
 */
static uint8_t mpu9250_check(struct hal_dev_s *dev)
{
    uint8_t mid = 0U;
    uint8_t ret = 1U;

    mpu9250_read_reg(dev, (uint8_t)MPU6500_WHO_AM_I, &mid);
    if (mid == (uint8_t)MPU6500_Device_ID) {
        ret = 0U;
    }
    return ret;
}

/**
 * @brief MPU9250 自测试
 *
 * 启用自测试模式，比较偏置变化是否在合理范围。
 * @param[in] dev HAL 设备指针
 * @return 0 通过, -1 失败
 */
static int mpu9250_selftest(struct hal_dev_s *dev)
{
    uint8_t asel;
    uint8_t gsel;
    struct mpu9250_report dat;
    float axf;
    float ayf;
    float azf;
    float gxf;
    float gyf;
    float gzf;
    float axfTst;
    float ayfTst;
    float azfTst;
    float gxfTst;
    float gyfTst;
    float gzfTst;
    float axfDiff;
    float ayfDiff;
    float azfDiff;
    float gxfDiff;
    float gyfDiff;
    float gzfDiff;
    float gRange;
    float aRange;
    uint32_t scrap;
    int ret = -1;

    aRange = mpu9250_get_full_scale_accel_GPL(dev);
    gRange = mpu9250_get_full_scale_gyro_DPL(dev);

    for (scrap = 0U; scrap < 20U; scrap++) {
        mpu9250_measure(dev, &dat);
        mpu9250_delay_ms(2U);
    }

    gxf = (float)dat.gyro[0] * gRange;
    gyf = (float)dat.gyro[1] * gRange;
    gzf = (float)dat.gyro[2] * gRange;
    axf = (float)dat.acc[0]  * aRange;
    ayf = (float)dat.acc[1]  * aRange;
    azf = (float)dat.acc[2]  * aRange;

    mpu9250_read_reg(dev, (uint8_t)MPU6500_GYRO_CONFIG, &gsel);
    mpu9250_read_reg(dev, (uint8_t)MPU6500_ACCEL_CONFIG, &asel);
    mpu9250_write_reg(dev, (uint8_t)MPU6500_GYRO_CONFIG, (uint8_t)(0xE0U | gsel));
    mpu9250_write_reg(dev, (uint8_t)MPU6500_ACCEL_CONFIG, (uint8_t)(0xE0U | asel));

    mpu9250_delay_ms(10U);
    mpu9250_measure(dev, &dat);
    gxfTst = (float)dat.gyro[0] * gRange;
    gyfTst = (float)dat.gyro[1] * gRange;
    gzfTst = (float)dat.gyro[2] * gRange;
    axfTst = (float)dat.acc[0]  * aRange;
    ayfTst = (float)dat.acc[1]  * aRange;
    azfTst = (float)dat.acc[2]  * aRange;

    mpu9250_write_reg(dev, (uint8_t)MPU6500_GYRO_CONFIG, gsel);
    mpu9250_write_reg(dev, (uint8_t)MPU6500_ACCEL_CONFIG, asel);

    gxfDiff = gxfTst - gxf;
    gyfDiff = gyfTst - gyf;
    gzfDiff = gzfTst - gzf;
    axfDiff = axfTst - axf;
    ayfDiff = ayfTst - ayf;
    azfDiff = azfTst - azf;

    if ((mpu9250_evaluate_selftest_inline((float)MPU6500_ST_GYRO_LOW, (float)MPU6500_ST_GYRO_HIGH, gxfDiff))
        && (mpu9250_evaluate_selftest_inline(-(float)MPU6500_ST_GYRO_HIGH, -(float)MPU6500_ST_GYRO_LOW, gyfDiff))
        && (mpu9250_evaluate_selftest_inline((float)MPU6500_ST_GYRO_LOW, (float)MPU6500_ST_GYRO_HIGH, gzfDiff))
        && (mpu9250_evaluate_selftest_inline((float)MPU6500_ST_ACCEL_LOW * 0.001f, (float)MPU6500_ST_ACCEL_HIGH * 0.001f, axfDiff))
        && (mpu9250_evaluate_selftest_inline((float)MPU6500_ST_ACCEL_LOW * 0.001f, (float)MPU6500_ST_ACCEL_HIGH * 0.001f, ayfDiff))
        && (mpu9250_evaluate_selftest_inline((float)MPU6500_ST_ACCEL_LOW * 0.001f, (float)MPU6500_ST_ACCEL_HIGH * 0.001f, azfDiff))) {
        ret = 0;
    }

    return ret;
}

/**
 * @brief 自测试值范围判断
 * @param[in] low   下限
 * @param[in] high  上限
 * @param[in] value 待判断值
 * @return true 在范围内, false 超出范围
 */
static bool mpu9250_evaluate_selftest_inline(float low, float high, float value)
{
    bool ret = true;

    if ((value < low) || (value > high)) {
        ret = false;
    }
    return ret;
}

/**
 * @brief 设置陀螺仪数字低通滤波器截止频率
 * @param[in] dev  HAL 设备指针
 * @param[in] freq 截止频率 (Hz)
 */
static void mpu9250_set_gyro_dlpf_freq(struct hal_dev_s *dev, unsigned int freq)
{
    uint8_t tmp = 0U;

    mpu9250_read_reg(dev, (uint8_t)MPU6500_CONFIG, &tmp);
    tmp = (uint8_t)(tmp & 0xF8U);
    if (freq > 250U) {
        tmp = (uint8_t)(tmp | 0x07U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_CONFIG, tmp);
    } else if ((freq <= 250U) && (freq > 184U)) {
        tmp = (uint8_t)(tmp | 0x00U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_CONFIG, tmp);
    } else if ((freq <= 184U) && (freq > 92U)) {
        tmp = (uint8_t)(tmp | 0x01U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_CONFIG, tmp);
    } else if ((freq <= 92U) && (freq > 41U)) {
        tmp = (uint8_t)(tmp | 0x02U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_CONFIG, tmp);
    } else if ((freq <= 41U) && (freq > 20U)) {
        tmp = (uint8_t)(tmp | 0x03U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_CONFIG, tmp);
    } else if ((freq <= 20U) && (freq > 10U)) {
        tmp = (uint8_t)(tmp | 0x04U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_CONFIG, tmp);
    } else if ((freq <= 10U) && (freq > 5U)) {
        tmp = (uint8_t)(tmp | 0x05U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_CONFIG, tmp);
    } else if (freq <= 5U) {
        tmp = (uint8_t)(tmp | 0x06U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_CONFIG, tmp);
    } else {
        /* no action */
    }
}

/**
 * @brief 设置加速度计数字低通滤波器截止频率
 * @param[in] dev  HAL 设备指针
 * @param[in] freq 截止频率 (Hz)
 */
static void mpu9250_set_accel_dlpf_freq(struct hal_dev_s *dev, unsigned int freq)
{
    uint8_t tmp = 0U;

    if (freq > 460U) {
        tmp = (uint8_t)(tmp | 0x08U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_ACCEL_CONFIG_2, tmp);
    } else if ((freq <= 460U) && (freq > 184U)) {
        tmp = (uint8_t)(tmp | 0x00U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_ACCEL_CONFIG_2, tmp);
    } else if ((freq <= 184U) && (freq > 92U)) {
        tmp = (uint8_t)(tmp | 0x01U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_ACCEL_CONFIG_2, tmp);
    } else if ((freq <= 92U) && (freq > 41U)) {
        tmp = (uint8_t)(tmp | 0x02U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_ACCEL_CONFIG_2, tmp);
    } else if ((freq <= 41U) && (freq > 20U)) {
        tmp = (uint8_t)(tmp | 0x03U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_ACCEL_CONFIG_2, tmp);
    } else if ((freq <= 20U) && (freq > 10U)) {
        tmp = (uint8_t)(tmp | 0x04U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_ACCEL_CONFIG_2, tmp);
    } else if ((freq <= 10U) && (freq > 5U)) {
        tmp = (uint8_t)(tmp | 0x05U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_ACCEL_CONFIG_2, tmp);
    } else if (freq <= 5U) {
        tmp = (uint8_t)(tmp | 0x06U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_ACCEL_CONFIG_2, tmp);
    } else {
        /* no action */
    }
}

/**
 * @brief 设置陀螺仪满量程
 * @param[in] dev   HAL 设备指针
 * @param[in] range 量程 (250/500/1000/2000 dps)
 */
static void mpu9250_set_gyro_range(struct hal_dev_s *dev, unsigned int range)
{
    uint8_t tmp = 0U;

    mpu9250_read_reg(dev, (uint8_t)MPU6500_GYRO_CONFIG, &tmp);
    tmp = (uint8_t)(tmp & 0xE7U);
    if (range == 2000U) {
        tmp = (uint8_t)(tmp | 0x18U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_GYRO_CONFIG, tmp);
    } else if (range == 1000U) {
        tmp = (uint8_t)(tmp | 0x10U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_GYRO_CONFIG, tmp);
    } else if (range == 500U) {
        tmp = (uint8_t)(tmp | 0x08U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_GYRO_CONFIG, tmp);
    } else if (range == 250U) {
        tmp = (uint8_t)(tmp | 0x00U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_GYRO_CONFIG, tmp);
    } else {
        /* no action */
    }
}

/**
 * @brief 设置加速度计满量程
 * @param[in] dev   HAL 设备指针
 * @param[in] range 量程 (2/4/8/16 G)
 */
static void mpu9250_set_accel_range(struct hal_dev_s *dev, unsigned int range)
{
    uint8_t tmp = 0U;

    if (range == 16U) {
        tmp = 0x18U;
        mpu9250_write_reg(dev, (uint8_t)MPU6500_ACCEL_CONFIG, tmp);
    } else if (range == 8U) {
        tmp = 0x10U;
        mpu9250_write_reg(dev, (uint8_t)MPU6500_ACCEL_CONFIG, tmp);
    } else if (range == 4U) {
        tmp = 0x08U;
        mpu9250_write_reg(dev, (uint8_t)MPU6500_ACCEL_CONFIG, tmp);
    } else if (range == 2U) {
        tmp = 0x00U;
        mpu9250_write_reg(dev, (uint8_t)MPU6500_ACCEL_CONFIG, tmp);
    } else {
        /* no action */
    }
}

/**
 * @brief 读取 MPU9250 所有传感器（加速度/陀螺仪/温度/磁力计）原始数据
 *
 * 一次性读取 21 字节原始数据并解析到报告中。
 * @param[in]  dev HAL 设备指针
 * @param[out] dat 传感器报告结构体
 */
static void mpu9250_measure(struct hal_dev_s *dev, struct mpu9250_report *dat)
{
    uint8_t buffer[21];

    mpu9250_read_muhali(dev, (uint8_t)(MPU6500_ACCEL_XOUT_H), buffer, 21U);
    { uint16_t tmp = ((uint16_t)(int8_t)buffer[0] << 8U) | (uint16_t)buffer[1]; dat->acc[0] = (int16_t)(int32_t)tmp; }
    { uint16_t tmp = ((uint16_t)(int8_t)buffer[2] << 8U) | (uint16_t)buffer[3]; dat->acc[1] = (int16_t)(int32_t)tmp; }
    { uint16_t tmp = ((uint16_t)(int8_t)buffer[4] << 8U) | (uint16_t)buffer[5]; dat->acc[2] = (int16_t)(int32_t)tmp; }

    { uint16_t tmp = ((uint16_t)(int8_t)buffer[6] << 8U) | (uint16_t)buffer[7]; dat->temp = (int16_t)(int32_t)tmp; }

    { uint16_t tmp = ((uint16_t)(int8_t)buffer[8] << 8U) | (uint16_t)buffer[9]; dat->gyro[0] = (int16_t)(int32_t)tmp; }
    { uint16_t tmp = ((uint16_t)(int8_t)buffer[10] << 8U) | (uint16_t)buffer[11]; dat->gyro[1] = (int16_t)(int32_t)tmp; }
    { uint16_t tmp = ((uint16_t)(int8_t)buffer[12] << 8U) | (uint16_t)buffer[13]; dat->gyro[2] = (int16_t)(int32_t)tmp; }

    { uint16_t tmp = ((uint16_t)(int8_t)buffer[16] << 8U) | (uint16_t)buffer[15]; dat->mag[0] = (int16_t)(int32_t)tmp; }
    { uint16_t tmp = ((uint16_t)(int8_t)buffer[18] << 8U) | (uint16_t)buffer[17]; dat->mag[1] = (int16_t)(int32_t)tmp; }
    { uint16_t tmp = ((uint16_t)(int8_t)buffer[20] << 8U) | (uint16_t)buffer[19]; dat->mag[2] = (int16_t)(int32_t)tmp; }
}

/**
 * @brief 初始化 MPU9250 传感器
 *
 * 复位设备、配置电源管理、配置陀螺仪/加速度计量程和滤波器、
 * 初始化 AK8963 磁力计 I2C 通道。
 * @param[in] dev HAL 设备指针
 * @return 0 成功, -1 失败
 */
static int mpu9250_init(struct hal_dev_s *dev)
{
    struct hal_spi_cfg_s cfg;
    uint8_t id = 0U;
    uint8_t buff[3];
    int ret = -1;

    cfg.width = 8U;
    cfg.mode = (uint16_t)(HAL_SPI_MODE_3 | HAL_SPI_MSB);
    cfg.speed = 1000000U;

    (void)hal_spi_configure(dev, &cfg);

    mpu9250_write_reg(dev, (uint8_t)MPU6500_PWR_MGMT_1, 0x80U);
    mpu9250_delay_ms(100U);
    mpu9250_write_reg(dev, (uint8_t)MPU6500_PWR_MGMT_1, 0x01U);
    mpu9250_write_reg(dev, (uint8_t)MPU6500_PWR_MGMT_2, 0x00U);

    mpu9250_write_reg(dev, (uint8_t)MPU6500_INT_ENABLE, 0x01U);
    mpu9250_write_reg(dev, (uint8_t)MPU6500_INT_PIN_CFG, 0xB0U);

    mpu9250_write_reg(dev, (uint8_t)MPU6500_USER_CTRL, 0x30U);
    mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_MST_CTRL, 0x4DU);

    mpu9250_write_reg(dev, (uint8_t)MPU6500_SMPLRT_DIV, 0x01U);
    mpu9250_write_reg(dev, (uint8_t)MPU6500_CONFIG, 0x01U);
    mpu9250_write_reg(dev, (uint8_t)MPU6500_GYRO_CONFIG, 0x18U);
    mpu9250_write_reg(dev, (uint8_t)MPU6500_ACCEL_CONFIG, 0x10U);
    mpu9250_write_reg(dev, (uint8_t)MPU6500_ACCEL_CONFIG_2, 0x00U);

    if (mpu9250_check(dev) == 0U) {
        (void)mpu9250_ak8963_check(dev);

        mpu9250_ak8963_write_reg(dev, (uint8_t)AK8963_CNTL2, 0x01U);
        mpu9250_delay_ms(1U);
        mpu9250_ak8963_write_reg(dev, (uint8_t)AK8963_CNTL1, 0x10U);
        mpu9250_delay_ms(1U);
        mpu9250_ak8963_write_reg(dev, (uint8_t)AK8963_CNTL1, 0x1FU);
        mpu9250_ak8963_read_reg(dev, (uint8_t)AK8963_CNTL1, &id);
        mpu9250_delay_ms(1U);
        mpu9250_ak8963_read_regs(dev, (uint8_t)AK8963_ASAX, buff, 3U);

        mpu9250_ak8963_write_reg(dev, (uint8_t)AK8963_CNTL1, 0x16U);

        mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_MST_CTRL, 0x5DU);
        mpu9250_delay_ms(1U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV0_ADDR, (uint8_t)(AK8963_I2C_ADDR | 0x80U));
        mpu9250_delay_ms(1U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV0_REG, (uint8_t)AK8963_ST1);
        mpu9250_delay_ms(1U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV0_CTRL, (uint8_t)(MPU6500_I2C_SLVx_EN | 8U));
        mpu9250_delay_ms(1U);

        mpu9250_delay_ms(1U);

        mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_SLV4_CTRL, 0x09U);
        mpu9250_delay_ms(1U);
        mpu9250_write_reg(dev, (uint8_t)MPU6500_I2C_MST_DELAY_CTRL, 0x81U);
        mpu9250_delay_ms(1U);

        cfg.speed = 10000000U;
        (void)hal_spi_configure(dev, &cfg);
        ret = 0;
    }
    return ret;
}

/**
 * @brief 打开 MPU9250 设备
 * @param[in] dev   HAL 设备指针
 * @param[in] oflag 打开标志
 * @return 0 成功
 */
static int mpu9250_open(struct hal_dev_s *dev, uint16_t oflag)
{
    (void)dev;
    (void)oflag;
    return 0;
}

/**
 * @brief 关闭 MPU9250 设备
 * @param[in] dev HAL 设备指针
 * @return 0 成功
 */
static int mpu9250_close(struct hal_dev_s *dev)
{
    (void)dev;
    return 0;
}

/**
 * @brief 读取 MPU9250 传感器数据
 *
 * 读取加速度计、陀螺仪、磁力计和温度数据，
 * 转换为物理单位后填入 IMU 报告结构体。
 * @param[in]  dev    HAL 设备指针
 * @param[out] buffer IMU 报告缓冲区
 * @param[in]  size   缓冲区大小
 * @param[in]  pos    读取位置（未使用）
 * @return size（全部读取）
 */
static int mpu9250_read(struct hal_dev_s *dev, void *buffer, int size, int pos)
{
    uint8_t num;
    struct mpu9250_report rept;
    void *vbuf = buffer;
#pragma cppcheck_suppress misra-c2012-11.5
    struct imu_report_s *imu = (struct imu_report_s *)vbuf;
    void *pdata = dev->priv_data;
#pragma cppcheck_suppress misra-c2012-11.5
    struct mpu6050_config_s *config = (struct mpu6050_config_s *)pdata;
    int ret = size;

    (void)pos;

    num = (uint8_t)((uint32_t)size / (uint32_t)sizeof(struct imu_report_s));
    while (num > 0U) {
        mpu9250_measure(dev, &rept);

        imu->acc.data[0] = (float)rept.acc[0] * config->acc_scale;
        imu->acc.data[1] = (float)rept.acc[1] * config->acc_scale;
        imu->acc.data[2] = (float)rept.acc[2] * config->acc_scale;

        imu->gyro.data[0] = (float)rept.gyro[0] * config->gyro_scale;
        imu->gyro.data[1] = (float)rept.gyro[1] * config->gyro_scale;
        imu->gyro.data[2] = (float)rept.gyro[2] * config->gyro_scale;

        imu->acc.temperature = 36.53f + (float)rept.temp / 340.0f;
        imu->gyro.temperature = imu->acc.temperature;

        imu++;
        num--;
    }
    return ret;
}

/**
 * @brief 写 MPU9250 设备（桩函数，未实现）
 * @param[in] dev    HAL 设备指针
 * @param[in] buffer 写入数据指针
 * @param[in] size   数据大小
 * @param[in] pos    写入位置
 * @return 0
 */
static int mpu9250_write(struct hal_dev_s *dev, const void *buffer, int size, int pos)
{
    (void)dev;
    (void)buffer;
    (void)pos;
    (void)size;
    return 0;
}

/**
 * @brief MPU9250 设备 IO 控制
 *
 * 支持设置加速度计量程、陀螺仪量程、滤波器频率，
 * 以及获取比例因子。
 * @param[in] dev  HAL 设备指针
 * @param[in] cmd  控制命令
 * @param[in] args 命令参数/返回值指针
 * @return 0
 */
static int mpu9250_control(struct hal_dev_s *dev, uint8_t cmd, void *args)
{
#pragma cppcheck_suppress misra-c2012-11.5
    uint32_t *dat = (uint32_t *)args;
#pragma cppcheck_suppress misra-c2012-11.5
    float *f = (float *)args;

    switch (cmd) {
        case (uint8_t)MPU9250_CMD_SET_ACCEL_RANGE:
            mpu9250_set_accel_range(dev, *dat);
            break;
        case (uint8_t)MPU9250_CMD_SET_GYRO_RANGE:
            mpu9250_set_gyro_range(dev, *dat);
            break;
        case (uint8_t)MPU9250_CMD_SET_ACCEL_DLPF:
            mpu9250_set_accel_dlpf_freq(dev, *dat);
            break;
        case (uint8_t)MPU9250_CMD_SET_GYRO_DLPF:
            mpu9250_set_gyro_dlpf_freq(dev, *dat);
            break;
        case (uint8_t)MPU9250_CMD_GET_ACCEL_SCALE:
            *f = mpu9250_get_full_scale_accel_GPL(dev);
            break;
        case (uint8_t)MPU9250_CMD_GET_GYRO_SCALE:
            *f = mpu9250_get_full_scale_gyro_DPL(dev);
            break;
        case (uint8_t)MPU9250_CMD_GET_MAG_SCALE:
            *f = AK8963_uT_PER_LSB_4900;
            break;
        default:
            break;
    }
    return 0;
}

#pragma cppcheck_suppress misra-c2012-8.9
static struct hal_spi_dev_s       mpu9250_spi;
#pragma cppcheck_suppress misra-c2012-8.9
static struct mpu6050_config_s   mpu6050_config;

/**
 * @brief 注册 MPU9250 SPI 设备
 *
 * 初始化 SPI 总线配置（端口 0, CS=2, 速率 10MHz, SPI 模式 3），
 * 设置默认量程比例因子，注册到 HAL 设备管理框架。
 * @return hal_spi_device_register 的返回值
 */
static int mpu9250_register(void)
{
    mpu9250_spi.port = 0U;
    mpu9250_spi.cfg.speed = 10000000U;
    mpu9250_spi.cfg.mode = (uint16_t)(HAL_SPI_MODE_3 | HAL_SPI_MSB);
    mpu9250_spi.cfg.width = 8U;
    mpu9250_spi.cs_id = 2U;

    mpu9250_spi.dev.init = mpu9250_init;
    mpu9250_spi.dev.open = mpu9250_open;
    mpu9250_spi.dev.close = mpu9250_close;
    mpu9250_spi.dev.write = mpu9250_write;
    mpu9250_spi.dev.read = mpu9250_read;
    mpu9250_spi.dev.ioctl = mpu9250_control;
    mpu9250_spi.dev.priv_data = &mpu6050_config;

    mpu6050_config.acc_range = 8.0f;
    mpu6050_config.gyro_range = 2000.0f;
    mpu6050_config.acc_scale = 0.002387768f;
    mpu6050_config.gyro_scale = 0.001065185f;

    return (int)hal_spi_device_register(&mpu9250_spi, "mpu9250",
            HAL_O_RDWR | HAL_DEV_REMOVABLE | HAL_DEV_STANDALONE);
}
