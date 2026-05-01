#include "i2c.h"
#include <stdbool.h>
#include <stdint.h>
#include <device_types.h>
#include "litos.h"

/* Register addresses */
enum {
    IST8310_WHO_AM_I           = 0x00U,
    IST8310_WHO_AM_I_VALUE     = 0x10U,
    IST8310_STATUS_REGISTER1   = 0x02U,
    IST8310_OUTPUT_VALUE_X_L   = 0x03U,
    IST8310_OUTPUT_VALUE_X_H   = 0x04U,
    IST8310_OUTPUT_VALUE_Y_L   = 0x05U,
    IST8310_OUTPUT_VALUE_Y_H   = 0x06U,
    IST8310_OUTPUT_VALUE_Z_L   = 0x07U,
    IST8310_OUTPUT_VALUE_Z_H   = 0x08U,
    IST8310_STATUS_REGISTER2   = 0x09U,
    IST8310_CONTROL_REGISTER1  = 0x0AU,
    IST8310_CONTROL_REGISTER2  = 0x0BU,
    IST8310_STR                = 0x0CU,
    IST8310_OUTPUT_VALUE_T_L   = 0x1CU,
    IST8310_OUTPUT_VALUE_T_H   = 0x1DU,
    IST8310_CONTROL_REGISTER3  = 0x41U,
    IST8310_CONTROL_REGISTER4  = 0x42U,
};

/* Status register 1 bits */
enum {
    STAT1_DRDY = (1U << 0U),
    STAT1_DRO  = (1U << 1U),
};

/* Status register 2 bits */
enum {
    STAT2_INT = (1U << 3U),
};

/* Control register 1 bits */
enum {
    CTRL1_MODE_STDBY  = (0U << 0U),
    CTRL1_MODE_SINGLE = (1U << 0U),
};

/* Control register 2 bits */
enum {
    CTRL2_SRST = (1U << 0U),
    CTRL2_DRP  = (1U << 2U),
    CTRL2_DREN = (1U << 3U),
};

/* Self-test */
enum {
    STR_SELF_TEST_ON  = (1U << 6U),
    STR_SELF_TEST_OFF = (0U << 6U),
};

/* Control register 3 values */
enum {
    CTRL3_SAMPLEAVG_16 = 0x24U,
    CTRL3_SAMPLEAVG_8  = 0x1BU,
    CTRL3_SAMPLEAVG_4  = 0x12U,
    CTRL3_SAMPLEAVG_2  = 0x09U,
    CTRL3_SAMPLEAVG_0  = 0x00U,
};

/* Control register 4 */
enum {
    CTRL4_SRPD = 0xC0U,
};

/* Forward declarations for functions not visible to cppcheck */
int32_t i2c_transfer(struct lt_dev_s *dev, struct lt_i2c_msg_s *msg, uint16_t count);

static int32_t ist8310_init(struct lt_dev_s *dev)
{
    uint8_t reg_val;
    struct lt_i2c_msg_s msg;
    int32_t ret;

    reg_val = (uint8_t)IST8310_WHO_AM_I;
    msg.buff = &reg_val;
    msg.length = 1U;
    msg.flags = (uint16_t)LT_I2C_WR;
    (void)i2c_transfer(dev, &msg, 1);
    lt_msleep(10U);

    msg.buff = &reg_val;
    msg.length = 1U;
    msg.flags = (uint16_t)LT_I2C_RD;
    (void)i2c_transfer(dev, &msg, 1);

    if (reg_val != (uint8_t)IST8310_WHO_AM_I_VALUE) {
        ret = -1;
    } else {
        reg_val = (uint8_t)CTRL4_SRPD;
        (void)lt_i2c_write_to_addr(dev, (uint8_t)IST8310_CONTROL_REGISTER4, &reg_val, 1);
        lt_msleep(10U);
        reg_val = (uint8_t)CTRL1_MODE_SINGLE;
        (void)lt_i2c_write_to_addr(dev, (uint8_t)IST8310_CONTROL_REGISTER1, &reg_val, 1);
        reg_val = (uint8_t)CTRL3_SAMPLEAVG_0;
        (void)lt_i2c_write_to_addr(dev, (uint8_t)IST8310_CONTROL_REGISTER3, &reg_val, 1);
        ret = 0;
    }

    return ret;
}

static int32_t ist8310_open(struct lt_dev_s *dev, uint16_t oflag)
{
    (void)dev;
    (void)oflag;
    return 0;
}

static int32_t ist8310_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos)
{
    /* cppcheck-suppress misra-c2012-11.5 */
    struct mag_report_s *data = (struct mag_report_s *)buffer;
    uint8_t buff[6];
    int16_t temp;
    int32_t ret;

    (void)pos;

    if (size < (int32_t)sizeof(struct mag_report_s)) {
        ret = -1;
    } else {
        uint16_t raw_val;

        (void)lt_i2c_read_from_addr(dev, (uint8_t)IST8310_STATUS_REGISTER1, buff, 1);

        (void)lt_i2c_read_from_addr(dev, (uint8_t)IST8310_OUTPUT_VALUE_X_L, buff, 6);
        raw_val = ((uint16_t)buff[1] << 8U) | (uint16_t)buff[0];
        temp = (int16_t)raw_val;
        data->data[1] = -(float)temp * 3.0f;
        raw_val = ((uint16_t)buff[3] << 8U) | (uint16_t)buff[2];
        temp = (int16_t)raw_val;
        data->data[0] = -(float)temp * 3.0f;
        raw_val = ((uint16_t)buff[5] << 8U) | (uint16_t)buff[4];
        temp = (int16_t)raw_val;
        data->data[2] = (float)temp * 3.0f;
        (void)lt_i2c_read_from_addr(dev, (uint8_t)IST8310_OUTPUT_VALUE_T_L, buff, 2);
        raw_val = ((uint16_t)buff[1] << 8U) | (uint16_t)buff[0];
        temp = (int16_t)raw_val;
        data->temperature = (float)temp * 0.1f;

        buff[0] = (uint8_t)CTRL1_MODE_SINGLE;
        (void)lt_i2c_write_to_addr(dev, (uint8_t)IST8310_CONTROL_REGISTER1, buff, 1);

        ret = size;
    }

    return ret;
}

static int32_t ist8310_write(struct lt_dev_s *dev, const void *buffer, int32_t size, int32_t pos)
{
    (void)dev;
    (void)buffer;
    (void)pos;
    return size;
}

static int32_t ist8310_ioctl(struct lt_dev_s *dev, uint8_t cmd, void *args)
{
    (void)dev;
    (void)cmd;
    (void)args;
    return 0;
}

static int32_t ist8310_close(struct lt_dev_s *dev)
{
    (void)dev;
    return 0;
}

static struct lt_i2c_dev_s ist8310;

/* cppcheck-suppress misra-c2012-8.4 */
int32_t ist8310_register(void)
{
    ist8310.port      = 0U;
    ist8310.address   = 0x0CU;
    { unsigned int tmp = (unsigned int)LT_I2C_WR | (unsigned int)LT_I2C_RD; ist8310.cfg.flags = (uint8_t)tmp; }
    ist8310.cfg.speed = 100000U;
    ist8310.cfg.width = 8U;

    ist8310.dev.init  = ist8310_init;
    ist8310.dev.open  = ist8310_open;
    ist8310.dev.close = ist8310_close;
    ist8310.dev.read  = ist8310_read;
    ist8310.dev.write = ist8310_write;
    ist8310.dev.ioctl = ist8310_ioctl;

    return i2c_device_register(&ist8310, "ist8310", O_RDWR | LT_DEVICE_FLAG_STANDALONE);
}
