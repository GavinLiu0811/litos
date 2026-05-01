#include "i2c.h"
#include <stdbool.h>
#include <stdint.h>
#include "device_types.h"
#include "litos.h"

#define VEML6040_I2C_ADDRESS    0x10U

/* Register addresses and bit definitions */
enum {
    VEML_REG_CONFIG       = 0x00U,
    VEML_REG_R_DATA       = 0x08U,
    VEML_REG_G_DATA       = 0x09U,
    VEML_REG_B_DATA       = 0x0AU,
    VEML_REG_W_DATA       = 0x0BU,
};

enum {
    VEML_BIT_IT_40MS      = 0x00U,
    VEML_BIT_IT_80MS      = 0x10U,
    VEML_BIT_IT_160MS     = 0x20U,
    VEML_BIT_IT_320MS     = 0x30U,
    VEML_BIT_IT_640MS     = 0x40U,
    VEML_BIT_IT_1280MS    = 0x50U,
};

enum {
    VEML_BIT_TRIG         = 0x04U,
    VEML_BIT_MODE_AUTO    = 0x00U,
    VEML_BIT_MODE_FORCE   = 0x01U,
    VEML_BIT_COLOR_EN     = 0x00U,
    VEML_BIT_COLOR_DIS    = 0x01U,
};

static int32_t veml6040_init(struct lt_dev_s *dev)
{
    uint8_t command[2] = {0U};
    int32_t ret;

    command[0] = (uint8_t)(VEML_BIT_IT_40MS | 0x06U);
    ret = lt_i2c_write_to_addr(dev, (uint8_t)VEML_REG_CONFIG, &command, 2);
    if (ret > 0) {
        ret = 0;
    } else {
        ret = -1;
    }

    return ret;
}

static int32_t veml6040_open(struct lt_dev_s *dev, uint16_t oflag)
{
    (void)dev;
    (void)oflag;
    return 0;
}

static int32_t veml6040_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos)
{
    /* cppcheck-suppress misra-c2012-11.5 */
    struct brightness_report_s *report = (struct brightness_report_s *)buffer;
    uint16_t ret_val;
    uint8_t  buf[2];
    int32_t result;

    (void)pos;

    if (size < (int32_t)sizeof(struct brightness_report_s)) {
        result = -1;
    } else {
        (void)lt_i2c_read_from_addr(dev, (uint8_t)VEML_REG_R_DATA, buf, 2);
        ret_val = ((uint16_t)buf[1] << 8U) | (uint16_t)buf[0];
        report->b[0] = (float)ret_val;

        (void)lt_i2c_read_from_addr(dev, (uint8_t)VEML_REG_G_DATA, buf, 2);
        ret_val = ((uint16_t)buf[1] << 8U) | (uint16_t)buf[0];
        report->b[1] = (float)ret_val;

        (void)lt_i2c_read_from_addr(dev, (uint8_t)VEML_REG_B_DATA, buf, 2);
        ret_val = ((uint16_t)buf[1] << 8U) | (uint16_t)buf[0];
        report->b[2] = (float)ret_val;

        (void)lt_i2c_read_from_addr(dev, (uint8_t)VEML_REG_W_DATA, buf, 2);
        ret_val = ((uint16_t)buf[1] << 8U) | (uint16_t)buf[0];
        report->b[3] = (float)ret_val;

        buf[0] = (uint8_t)(VEML_BIT_IT_40MS | 0x06U);
        buf[1] = 0U;

        (void)lt_i2c_write_to_addr(dev, (uint8_t)VEML_REG_CONFIG, &buf, 2);

        result = (int32_t)sizeof(struct brightness_report_s);
    }

    return result;
}

static struct lt_i2c_dev_s veml6040;

/* cppcheck-suppress misra-c2012-8.4 */
int32_t veml6040_register(void)
{
    veml6040.port      = 0U;
    veml6040.address   = VEML6040_I2C_ADDRESS;
    { unsigned int tmp = (unsigned int)LT_I2C_WR | (unsigned int)LT_I2C_RD; veml6040.cfg.flags = (uint8_t)tmp; }
    veml6040.cfg.speed = 20000U;
    veml6040.cfg.width = 8U;

    veml6040.dev.init  = veml6040_init;
    veml6040.dev.open  = veml6040_open;
    veml6040.dev.read  = veml6040_read;

    return i2c_device_register(&veml6040, "veml6040", O_RDONLY | LT_DEVICE_FLAG_STANDALONE);
}
