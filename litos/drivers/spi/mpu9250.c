#include <stdint.h>
#include <stdbool.h>
#include "hal_spi.h"
#include "hal_sensor.h"

#pragma cppcheck_suppress misra-c2012-8.9
/* Scale factors */
static const float MPU6500_DEG_PER_LSB_250  = 0.0076295109483482f;
#pragma cppcheck_suppress misra-c2012-8.9
static const float MPU6500_DEG_PER_LSB_500  = 0.0152587890625f;
#pragma cppcheck_suppress misra-c2012-8.9
static const float MPU6500_DEG_PER_LSB_1000 = 0.030517578125f;
#pragma cppcheck_suppress misra-c2012-8.9
static const float MPU6500_DEG_PER_LSB_2000 = 0.06103515625f;
#pragma cppcheck_suppress misra-c2012-8.9
static const float MPU6500_G_PER_LSB_2      = 0.00006103515625f;
#pragma cppcheck_suppress misra-c2012-8.9
static const float MPU6500_G_PER_LSB_4      = 0.0001220703125f;
#pragma cppcheck_suppress misra-c2012-8.9
static const float MPU6500_G_PER_LSB_8      = 0.000244140625f;
#pragma cppcheck_suppress misra-c2012-8.9
static const float MPU6500_G_PER_LSB_16     = 0.00048828125f;
#pragma cppcheck_suppress misra-c2012-8.9
static const float AK8963_uT_PER_LSB_4900   = 0.15f;

enum {
    MPU6500_ST_GYRO_LOW    = 10,
    MPU6500_ST_GYRO_HIGH   = 105,
    MPU6500_ST_ACCEL_LOW   = 300,
    MPU6500_ST_ACCEL_HIGH  = 950
};

enum {
    MPU6500_I2C_ADDR  = 0xD0U,
    MPU6500_Device_ID = 0x71U
};

enum {
    MPU6500_SELF_TEST_XG       = 0x00U,
    MPU6500_SELF_TEST_YG       = 0x01U,
    MPU6500_SELF_TEST_ZG       = 0x02U,
    MPU6500_SELF_TEST_XA       = 0x0DU,
    MPU6500_SELF_TEST_YA       = 0x0EU,
    MPU6500_SELF_TEST_ZA       = 0x0FU,
    MPU6500_XG_OFFSET_H        = 0x13U,
    MPU6500_XG_OFFSET_L        = 0x14U,
    MPU6500_YG_OFFSET_H        = 0x15U,
    MPU6500_YG_OFFSET_L        = 0x16U,
    MPU6500_ZG_OFFSET_H        = 0x17U,
    MPU6500_ZG_OFFSET_L        = 0x18U,
    MPU6500_SMPLRT_DIV         = 0x19U,
    MPU6500_CONFIG             = 0x1AU,
    MPU6500_GYRO_CONFIG        = 0x1BU,
    MPU6500_ACCEL_CONFIG       = 0x1CU,
    MPU6500_ACCEL_CONFIG_2     = 0x1DU,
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
    MPU6500_USER_CTRL          = 0x6AU,
    MPU6500_PWR_MGMT_1         = 0x6BU,
    MPU6500_PWR_MGMT_2         = 0x6CU,
    MPU6500_FIFO_COUNTH        = 0x72U,
    MPU6500_FIFO_COUNTL        = 0x73U,
    MPU6500_FIFO_R_W           = 0x74U,
    MPU6500_WHO_AM_I           = 0x75U,
    MPU6500_XA_OFFSET_H        = 0x77U,
    MPU6500_XA_OFFSET_L        = 0x78U,
    MPU6500_YA_OFFSET_H        = 0x7AU,
    MPU6500_YA_OFFSET_L        = 0x7BU,
    MPU6500_ZA_OFFSET_H        = 0x7DU,
    MPU6500_ZA_OFFSET_L        = 0x7EU
};

enum {
    MPU6500_I2C_SLVx_EN    = 0x80U,
    MPU6500_I2C_SLV4_DONE  = 0x40U,
    MPU6500_I2C_SLV4_NACK  = 0x10U
};

enum {
    AK8963_I2C_ADDR = 0x0CU,
    AK8963_Device_ID = 0x48U,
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
    AK8963_STATUS_HOFL = 0x08U
};

enum {
    MPU9250_CMD_SET_ACCEL_RANGE = 0,
    MPU9250_CMD_SET_GYRO_RANGE  = 1,
    MPU9250_CMD_SET_ACCEL_DLPF  = 2,
    MPU9250_CMD_SET_GYRO_DLPF   = 3,
    MPU9250_CMD_GET_ACCEL_SCALE = 4,
    MPU9250_CMD_GET_GYRO_SCALE  = 5,
    MPU9250_CMD_GET_MAG_SCALE   = 6
};

struct mpu9250_report {
    int16_t acc[3];
    int16_t gyro[3];
    int16_t mag[3];
    int16_t temp;
};

struct mpu6050_config_s {
    float acc_range;
    float gyro_range;
    float acc_scale;
    float gyro_scale;
    float mag_range;
    float mag_scale;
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
static int mpu9250_register(void);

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

static void mpu9250_delay_ms(uint32_t ms)
{
    volatile int i;
    volatile int j;

    for (i = (int)ms; i > 0; i--) {
        for (j = 10000; j > 0; j--) {
        }
    }
}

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

static bool mpu9250_evaluate_selftest_inline(float low, float high, float value)
{
    bool ret = true;

    if ((value < low) || (value > high)) {
        ret = false;
    }
    return ret;
}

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

static int mpu9250_open(struct hal_dev_s *dev, uint16_t oflag)
{
    (void)dev;
    (void)oflag;
    return 0;
}

static int mpu9250_close(struct hal_dev_s *dev)
{
    (void)dev;
    return 0;
}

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

static int mpu9250_write(struct hal_dev_s *dev, const void *buffer, int size, int pos)
{
    (void)dev;
    (void)buffer;
    (void)pos;
    (void)size;
    return 0;
}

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
