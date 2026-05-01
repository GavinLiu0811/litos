#include "hal_i2c.h"
#include <stdbool.h>
#include <stdint.h>

/* Forward declarations for functions not visible to cppcheck */
int32_t hal_i2c_transfer(struct hal_dev_s *dev, struct hal_i2c_msg_s *msg, int32_t count);
int hal_i2c_read_from_addr(struct hal_dev_s *dev, uint8_t reg, uint8_t *data, uint32_t len);
int hal_i2c_write_to_addr(struct hal_dev_s *dev, uint8_t reg, uint8_t *data, uint32_t len);
int32_t hal_i2c_device_register(struct hal_i2c_dev_s *dev, const char *name, int32_t flags);

typedef struct
{
    uint16_t C0, C1, C2, C3, C6, C8, C9, C10, C11, C12;
    uint32_t C4, C5, C7;
    uint8_t ver;
} fbm320_calib_data;

static void fbm320_delay_us(uint32_t ms)
{
    volatile int32_t i;
    volatile int32_t j;

    for (i = (int32_t)ms; i > 0; i--) {
        for (j = 20; j > 0; j--) {
        }
    }
}

struct fbm320_report_s {
    uint8_t mode;
    int32_t pressure;
    int32_t temp;
    fbm320_calib_data calib;
};

static fbm320_calib_data fbm320_calib;

static int fbm320_read8(struct hal_dev_s *dev, uint8_t reg, uint8_t *data)
{
    return hal_i2c_read_from_addr(dev, reg, data, 1);
}

static int fbm320_read32_data(struct hal_dev_s *dev, uint32_t *data)
{
    uint8_t value[3];
    int ret;

    ret = hal_i2c_read_from_addr(dev, 0xF6U, value, 3);
    *data = ((uint32_t)value[0] << 16U) | ((uint32_t)value[1] << 8U) | (uint32_t)value[2];
    return ret;
}

static int fbm320_write8(struct hal_dev_s *dev, uint8_t reg, uint8_t val)
{
    int ret;

    ret = hal_i2c_write_to_addr(dev, reg, &val, 1);

    return ret;
}

static bool fbm320_i2c_test(struct hal_dev_s *dev)
{
    uint8_t id_str;
    int ret;

    ret = fbm320_read8(dev, 0x6BU, &id_str);
    if (ret < 0) {
        (void)printf("==%s== get id failed\r\n", __func__);
    }

    (void)printf("==%s== %x\r\n", __func__, (unsigned int)id_str);

    return true;
}

static int fbm320_readCoefficients(struct hal_dev_s *dev)
{
    int ret = 0;
    uint8_t i;
    uint8_t tmp[2];
    uint16_t R[10];
    int result;

    result = -1;

    (void)memset(R, 0, sizeof(R));

    (void)fbm320_write8(dev, 0xE0U, 0xB6U);

    fbm320_delay_us(10000U);

    (void)fbm320_read8(dev, 0xA5U, &tmp[0]);
    (void)fbm320_read8(dev, 0xF4U, &tmp[1]);

    fbm320_calib.ver = (uint8_t)(((tmp[0] & 0x70U) >> 2U) | ((tmp[1] & 0xC0U) >> 6U));

    for (i = 0U; i < 9U; i++) {
        int done = 0;
        ret = fbm320_read8(dev, (uint8_t)(0xAAU + ((uint16_t)i * 2U)), &tmp[0]);
        if (ret < 0) {
            done = 1;
        }
        if (done == 0) {
            ret = fbm320_read8(dev, (uint8_t)(0xABU + ((uint16_t)i * 2U)), &tmp[1]);
            if (ret < 0) {
                done = 1;
            }
        }
        if (done != 0) {
            result = -1;
            break;
        }
        R[i] = (uint16_t)(((uint16_t)tmp[0] << 8U) | (uint16_t)tmp[1]);
    }

    ret = fbm320_read8(dev, 0xA4U, &tmp[0]);
    if (ret >= 0) {
        ret = fbm320_read8(dev, 0xF1U, &tmp[0]);
        if (ret >= 0) {
            R[9] = (uint16_t)(((uint16_t)tmp[0] << 8U) | (uint16_t)tmp[1]);

            /* Use R0~R9 calculate C0~C12 of FBM320-02 */
            fbm320_calib.C0 = (uint16_t)(R[0] >> 4U);
            fbm320_calib.C1 = (uint16_t)(((R[1] & 0xFF00U) >> 5U) | (R[2] & 7U));
            fbm320_calib.C2 = (uint16_t)(((R[1] & 0xFFU) << 1U) | (R[4] & 1U));
            fbm320_calib.C3 = (uint16_t)(R[2] >> 3U);
            fbm320_calib.C4 = ((uint32_t)R[3] << 2U) | ((uint32_t)R[0] & 3U);
            fbm320_calib.C5 = (uint16_t)(R[4] >> 1U);
            fbm320_calib.C6 = (uint16_t)(R[5] >> 3U);
            fbm320_calib.C7 = ((uint32_t)R[6] << 3U) | ((uint32_t)R[5] & 7U);
            fbm320_calib.C8 = (uint16_t)(R[7] >> 3U);
            fbm320_calib.C9 = (uint16_t)(R[8] >> 2U);
            fbm320_calib.C10 = (uint16_t)(((R[9] & 0xFF00U) >> 6U) | (R[8] & 3U));
            fbm320_calib.C11 = (uint16_t)(R[9] & 0xFFU);
            fbm320_calib.C12 = (uint16_t)(((R[0] & 0x0CU) << 1U) | (R[7] & 7U));

            (void)printf("==%s== ver:0x%x\r\n", __func__, (unsigned int)fbm320_calib.ver);

            result = 0;
        }
    }

    return result;
}

static int fbm320_init(struct hal_dev_s *dev)
{
    int ret;

    ret = fbm320_readCoefficients(dev);
    if (ret < 0) {
        ret = -1;
    } else {
        ret = fbm320_write8(dev, 0xF4U, 0x2EU);
        if (ret >= 0) {
            (void)printf("==%s== done\r\n", __func__);
            ret = 0;
        } else {
            ret = -1;
        }
    }

    return ret;
}

static int fbm320_measure(struct hal_dev_s *dev, struct fbm320_report_s *pf)
{
    int ret;

    pf->calib.C0 = fbm320_calib.C0;
    pf->calib.C1 = fbm320_calib.C1;
    pf->calib.C2 = fbm320_calib.C2;
    pf->calib.C3 = fbm320_calib.C3;
    pf->calib.C4 = fbm320_calib.C4;
    pf->calib.C5 = fbm320_calib.C5;
    pf->calib.C6 = fbm320_calib.C6;
    pf->calib.C7 = fbm320_calib.C7;
    pf->calib.C8 = fbm320_calib.C8;
    pf->calib.C9 = fbm320_calib.C9;
    pf->calib.C10 = fbm320_calib.C10;
    pf->calib.C11 = fbm320_calib.C11;
    pf->calib.C12 = fbm320_calib.C12;

    if (pf->mode != 0U) {
        uint32_t raw_val;
        ret = fbm320_read32_data(dev, &raw_val);
        if (ret < 0) {
            (void)printf("fbm320_read32_data failed\r\n");
            ret = -1;
        } else {
            pf->pressure = (int32_t)raw_val;
            ret = fbm320_write8(dev, 0xF4U, 0x2EU);
            if (ret < 0) {
                (void)printf("fbm320_write8 failed\r\n");
                ret = -1;
            }
        }
    } else {
        uint32_t raw_val;
        ret = fbm320_read32_data(dev, &raw_val);
        if (ret < 0) {
            (void)printf("fbm320_read32_data failed\r\n");
            ret = -1;
        } else {
            pf->temp = (int32_t)raw_val;
            ret = fbm320_write8(dev, 0xF4U, 0xF4U);
            if (ret < 0) {
                (void)printf("fbm320_write8 failed\r\n");
                ret = -1;
            }
        }
    }

    return ret;
}

static int fbm320_open(struct hal_dev_s *dev, uint16_t oflag)
{
    int ret;

    (void)oflag;

    if (fbm320_i2c_test(dev) == false) {
        ret = -1;
    } else {
        ret = 0;
    }

    return ret;
}

static int fbm320_read(struct hal_dev_s *dev, void *buffer, int size, int pos)
{
    int ret;
    /* cppcheck-suppress misra-c2012-11.5 */
    struct fbm320_report_s *data = (struct fbm320_report_s *)buffer;

    (void)pos;
    (void)size;

    ret = fbm320_measure(dev, data);
    if (ret < 0) {
        ret = -1;
    } else {
        ret = 1;
    }

    return ret;
}

static struct hal_i2c_dev_s fbm320_0;

/* cppcheck-suppress misra-c2012-8.4 */
int fbm320_register(void)
{
    fbm320_0.port      = 0U;
    fbm320_0.address   = 0x6CU;
    fbm320_0.cfg.flags = (uint8_t)(HAL_I2C_WR | HAL_I2C_RD);
    fbm320_0.cfg.speed = 1200000U;
    fbm320_0.cfg.width = 8U;

    fbm320_0.dev.init  = fbm320_init;
    fbm320_0.dev.open  = fbm320_open;
    fbm320_0.dev.close = NULL;
    fbm320_0.dev.read  = fbm320_read;
    fbm320_0.dev.write = NULL;
    fbm320_0.dev.ioctl = NULL;

    (void)hal_i2c_device_register(&fbm320_0, "fbm320_0", HAL_O_RDWR | HAL_DEV_STANDALONE);
    return 0;
}
