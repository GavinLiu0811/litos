#include "spi.h"
#include "litos.h"
#include "device_types.h"

/* Register addresses */
enum {
    SPL06_ADDR_PSR_B2 = 0x00,
    SPL06_ADDR_PSR_B1 = 0x01,
    SPL06_ADDR_PSR_B0 = 0x02,
    SPL06_ADDR_TMP_B2 = 0x03,
    SPL06_ADDR_TMP_B1 = 0x04,
    SPL06_ADDR_TMP_B0 = 0x05,
    SPL06_ADDR_PRS_CFG = 0x06,
    SPL06_ADDR_TMP_CFG = 0x07,
    SPL06_ADDR_MEAS_CFG = 0x08,
    SPL06_ADDR_CFG_REG = 0x09,
    SPL06_ADDR_INT_STS = 0x0A,
    SPL06_ADDR_FIFO_STS = 0x0B,
    SPL06_ADDR_RESET = 0x0C,
    SPL06_ADDR_ID = 0x0D,
    SPL06_ADDR_COEF = 0x10,
};

/* Timing constants */
enum {
    SPL06001_US = 1000,
    SPL06001_SAMPLE_INTERVAL = 10000,
};

/* Sensor limits — moved to function scope for MISRA 8.9 compliance */

/* Sensor type */
enum {
    SPL06_SENSOR_TEMPERATURE = 0,
    SPL06_SENSOR_PRESSURE = 1,
};

/* Self-test */
enum { SPL06_SELFTEST_DEPTH = 20 };

/* Oversampling rate */
enum {
    OR_1_TIMES = 0,     /* 3.6ms, 5Pa */
    OR_2_TIMES = 1,     /* 5.2ms, 2.5Pa<x<5Pa */
    OR_4_TIMES = 2,     /* 8.4ms, 2.5Pa */
    OR_8_TIMES = 3,     /* 14.8ms, 1.2Pa<x<2.5Pa */
    OR_16_TIMES = 4,    /* 27.6ms, 1.2Pa */
    OR_32_TIMES = 5,    /* 53.2ms, 0.9Pa */
    OR_64_TIMES = 6,    /* 104.4ms, 0.5Pa */
    OR_128_TIMES = 7,   /* 206.8ms, <0.5Pa */
    OR_MAX = OR_128_TIMES,
};

/* Measurement rate */
enum {
    MR_1_PR_SEC = 0,    /* 1 measurements pr.sec */
    MR_2_PR_SEC = 1,
    MR_4_PR_SEC = 2,
    MR_8_PR_SEC = 3,
    MR_16_PR_SEC = 4,
    MR_32_PR_SEC = 5,
    MR_64_PR_SEC = 6,
    MR_128_PR_SEC = 7,
    MR_MAX = MR_128_PR_SEC,
};

struct spl06_coef_s {
    int16_t c0;
    int16_t c1;
    int32_t c00;
    int32_t c10;
    int16_t c01;
    int16_t c11;
    int16_t c20;
    int16_t c21;
    int16_t c30;
};

struct spl06_data_tag {
    struct spl06_coef_s     coef;
    int32_t                 i32kp;
    int32_t                 i32kt;
    int32_t                 adc_t;
    uint8_t                 adc_t_inited;
};

/* SPL06_kScaleFactors moved inside spl06_set_rate for scope */

/* Forward declarations */
static int32_t spl06_open(struct lt_dev_s *dev, uint16_t oflag);
static int32_t spl06_init(struct lt_dev_s *dev);
static int32_t spl06_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos);
int32_t spl06_spi_register(void);

static int32_t spl06_register_write(struct lt_dev_s *dev, uint8_t reg, uint8_t val)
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
    send_buffer[1] = val;

    return spi_transfer(dev, &msg);
}

static int32_t spl06_register_read(struct lt_dev_s *dev, uint8_t reg, uint8_t *val)
{
    int32_t ret;
    struct lt_spi_msg_s msg;
    uint8_t send_buffer[2];
    uint8_t recv_buffer[2];

    msg.recv_buffer = recv_buffer;
    msg.send_buffer = send_buffer;
    msg.length      = 2U;
    msg.cs_release  = 1U;
    msg.cs_take     = 1U;

    send_buffer[0] = (uint8_t)(0x80U | (uint32_t)reg);
    send_buffer[1] = 0x00U;
    recv_buffer[0] = 0x00U;
    recv_buffer[1] = 0x00U;
    ret = spi_transfer(dev, &msg);

    *val = recv_buffer[1];
    return ret;
}

static int32_t spl06_read_multi(struct lt_dev_s *dev, uint8_t reg, uint8_t *buff, int32_t num)
{
    int32_t ret;
    uint8_t cmd = (uint8_t)(0x80U | (uint32_t)reg);
    struct lt_spi_msg_s msg;

    msg.recv_buffer = NULL;
    msg.send_buffer = &cmd;
    msg.length      = 1U;
    msg.cs_take     = 1U;
    msg.cs_release  = 0U;

    (void)spi_transfer(dev, &msg);

    msg.recv_buffer = buff;
    msg.send_buffer = NULL;
    msg.length      = (unsigned int)num;
    msg.cs_take     = 0U;
    msg.cs_release  = 1U;

    ret = spi_transfer(dev, &msg);
    return ret;
}

static struct spl06_data_tag *spl06_priv_to_tag(void *priv_data)
{
    struct spl06_data_tag *tag;
    (void)memcpy(&tag, &priv_data, sizeof(tag));
    return tag;
}

static struct baro_report_s *spl06_buf_to_report(void *buffer)
{
    struct baro_report_s *report;
    (void)memcpy(&report, &buffer, sizeof(report));
    return report;
}

static int32_t spl06_read_coef(struct lt_dev_s *dev)
{
    int32_t ret;
    struct spl06_data_tag *pspl06 = spl06_priv_to_tag(dev->priv_data);

    uint8_t coef_or = 0U;
    uint8_t coef_buf[18] = {0U};

    ret = spl06_read_multi(dev, SPL06_ADDR_COEF, coef_buf, (int32_t)18);
    if (ret >= 1)
    {
        int32_t ci;
        for (ci = 0; ci < 18; ci++)
        {
            coef_or |= coef_buf[ci];
        }

        if (coef_or == 0U)
        {
            ret = -1;
        }
        else
        {
            uint16_t h;
            uint16_t l;

            /* c0 = (buf[0]<<4) | (buf[1]>>4), sign-extend 12-bit */
            h = (uint16_t)((uint16_t)coef_buf[0] << 4U);
            l = (uint16_t)((uint16_t)coef_buf[1] >> 4U);
            {
                uint16_t c0_val = (uint16_t)((uint16_t)(h & 0x0FF0U) | (uint16_t)(l & 0x000FU));
                pspl06->coef.c0 = (int16_t)c0_val;
                if ((c0_val & 0x0800U) != 0U)
                {
                    c0_val = (uint16_t)(c0_val | 0xF000U);
                    pspl06->coef.c0 = (int16_t)c0_val;
                }
            }

            /* c1 = ((buf[1]&0xF)<<8) | buf[2], sign-extend 12-bit */
            h = (uint16_t)((uint16_t)(coef_buf[1] & 0x0FU) << 8U);
            l = (uint16_t)coef_buf[2];
            {
                uint16_t c1_val = (uint16_t)((uint16_t)(h & 0x0F00U) | (uint16_t)(l & 0x00FFU));
                pspl06->coef.c1 = (int16_t)c1_val;
                if ((c1_val & 0x0800U) != 0U)
                {
                    c1_val = (uint16_t)(c1_val | 0xF000U);
                    pspl06->coef.c1 = (int16_t)c1_val;
                }
            }

            /* c00 = (buf[3]<<12) | (buf[4]<<4) | (buf[5]>>4), sign-extend 20-bit */
            {
                uint32_t c00_raw;
                c00_raw = ((uint32_t)coef_buf[3] << 12U);
                c00_raw = c00_raw | ((uint32_t)coef_buf[4] << 4U);
                c00_raw = c00_raw | ((uint32_t)coef_buf[5] >> 4U);
                {
                    uint32_t c00_tmp = (c00_raw & 0x000FFFFFU);
                    pspl06->coef.c00 = (int32_t)c00_tmp;
                    if ((c00_tmp & 0x080000U) != 0U)
                    {
                        c00_tmp = (c00_tmp | 0xFFF00000U);
                        pspl06->coef.c00 = (int32_t)c00_tmp;
                    }
                }
            }

            /* c10 = ((buf[5]&0xF)<<16) | (buf[6]<<8) | buf[7], sign-extend 20-bit */
            {
                uint32_t c10_raw;
                c10_raw = ((uint32_t)(coef_buf[5] & 0x0FU) << 16U);
                c10_raw = c10_raw | ((uint32_t)coef_buf[6] << 8U);
                c10_raw = c10_raw | (uint32_t)coef_buf[7];
                {
                    uint32_t c10_tmp = (c10_raw & 0x000FFFFFU);
                    pspl06->coef.c10 = (int32_t)c10_tmp;
                    if ((c10_tmp & 0x080000U) != 0U)
                    {
                        c10_tmp = (c10_tmp | 0xFFF00000U);
                        pspl06->coef.c10 = (int32_t)c10_tmp;
                    }
                }
            }

            /* c01 = (buf[8]<<8) | buf[9] */
            {
                uint16_t c01_val = (uint16_t)((uint16_t)coef_buf[8] << 8U) | (uint16_t)coef_buf[9];
                pspl06->coef.c01 = (int16_t)c01_val;
            }

            /* c11 = (buf[10]<<8) | buf[11] */
            {
                uint16_t c11_val = (uint16_t)((uint16_t)coef_buf[10] << 8U) | (uint16_t)coef_buf[11];
                pspl06->coef.c11 = (int16_t)c11_val;
            }

            /* c20 = (buf[12]<<8) | buf[13] */
            {
                uint16_t c20_val = (uint16_t)((uint16_t)coef_buf[12] << 8U) | (uint16_t)coef_buf[13];
                pspl06->coef.c20 = (int16_t)c20_val;
            }

            /* c21 = (buf[14]<<8) | buf[15] */
            {
                uint16_t c21_val = (uint16_t)((uint16_t)coef_buf[14] << 8U) | (uint16_t)coef_buf[15];
                pspl06->coef.c21 = (int16_t)c21_val;
            }

            /* c30 = (buf[16]<<8) | buf[17] */
            {
                uint16_t c30_val = (uint16_t)((uint16_t)coef_buf[16] << 8U) | (uint16_t)coef_buf[17];
                pspl06->coef.c30 = (int16_t)c30_val;
            }
        }
    }

    return ret;
}

static int32_t spl06_set_rate(struct lt_dev_s *dev, uint8_t type, uint8_t smpl_rate, uint8_t oversmpl_rate)
{
    static const uint32_t kScaleFactors[] = {524288U, 1572864U, 3670016U, 7864320U, 253952U, 516096U, 1040384U, 2088960U};
    int32_t res = 0;
    uint8_t reg = 0U;
    uint8_t temp_reg = 0U;
    uint32_t temp_kpkt = kScaleFactors[OR_1_TIMES]; /* default oversampling */
    struct spl06_data_tag *pspl06 = spl06_priv_to_tag(dev->priv_data);

    reg = (uint8_t)((uint8_t)(smpl_rate << 4U) | oversmpl_rate);
    temp_kpkt = kScaleFactors[oversmpl_rate];

    if (type == (uint8_t)SPL06_SENSOR_PRESSURE)
    {
        pspl06->i32kp = (int32_t)temp_kpkt;
        (void)spl06_register_write(dev, SPL06_ADDR_PRS_CFG, reg);
        if (oversmpl_rate > (uint8_t)OR_8_TIMES)
        {
            res += spl06_register_read(dev, SPL06_ADDR_CFG_REG, &reg);
            temp_reg = (uint8_t)(reg | 0x04U);
            res += spl06_register_write(dev, SPL06_ADDR_CFG_REG, temp_reg);
        }
    }
    if (type == (uint8_t)SPL06_SENSOR_TEMPERATURE)
    {
        pspl06->i32kt = (int32_t)temp_kpkt;
        temp_reg = (uint8_t)(reg | 0x80U);
        res += spl06_register_write(dev, SPL06_ADDR_TMP_CFG, temp_reg);
        if (oversmpl_rate > (uint8_t)OR_8_TIMES)
        {
            res += spl06_register_read(dev, SPL06_ADDR_CFG_REG, &reg);
            temp_reg = (uint8_t)(reg | 0x08U);
            res += spl06_register_write(dev, SPL06_ADDR_CFG_REG, temp_reg);
        }
    }
    return res;
}

static int32_t spl06_open(struct lt_dev_s *dev, uint16_t oflag)
{
    (void)dev;
    (void)oflag;
    return 0;
}

static int32_t spl06_init(struct lt_dev_s *dev)
{
    int32_t ret = 0;
    uint8_t reg = 0U;
    uint8_t i = 0U;

    lt_msleep(1000U);
    (void)spl06_register_write(dev, SPL06_ADDR_RESET, 0x89U);
    lt_msleep(200U);
    (void)spl06_register_read(dev, SPL06_ADDR_ID, &reg);
    if (reg != 0x10U)
    {
        ret = -1;
    }

    if (ret == 0)
    {
        ret = spl06_register_read(dev, SPL06_ADDR_MEAS_CFG, &reg);
        if (ret == 0)
        {
            ret = -1;
        }
    }

    if (ret != 0)
    {
        /* already failed */
    }
    else
    {
        while ((reg & 0xC0U) != 0xC0U)
        {
            (void)spl06_register_read(dev, SPL06_ADDR_MEAS_CFG, &reg);
            i++;
            if (i >= 100U)
            {
                ret = -1;
                break;
            }
            lt_msleep(50U);
        }
    }

    if (ret == 0)
    {
        lt_msleep(100U);
        ret = spl06_read_coef(dev);

        if (ret >= 1)
        {
            (void)spl06_set_rate(dev, SPL06_SENSOR_TEMPERATURE, (uint8_t)MR_4_PR_SEC, (uint8_t)OR_4_TIMES);
            (void)spl06_set_rate(dev, SPL06_SENSOR_PRESSURE, (uint8_t)MR_128_PR_SEC, (uint8_t)OR_32_TIMES);
            reg = 0x07U;
            (void)spl06_register_write(dev, SPL06_ADDR_MEAS_CFG, reg);
            ret = 0;
        }
        else
        {
            ret = -1;
        }
    }

    return ret;
}

static int32_t spl06_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos)
{
    /* Sensor limits — local const for MISRA 8.9 */
    const float spl06_t_min = -40.0f;
    const float spl06_t_max = 85.0f;
    const float spl06_p_min = 300.0f;
    const float spl06_p_max = 120000.0f;

    int32_t ret = 0;
    uint8_t status = 0U;
    uint8_t buf[6] = {0U};
    int32_t adc_t = 0;
    int32_t adc_p = 0;
    float temperature = 0.0f;
    float pressure = 0.0f;
    struct spl06_data_tag *pspl06 = spl06_priv_to_tag(dev->priv_data);
    struct baro_report_s *report = spl06_buf_to_report(buffer);

    (void)size;
    (void)pos;

    ret = spl06_register_read(dev, SPL06_ADDR_MEAS_CFG, &status);
    if (ret >= 0)
    {
        if ((status & 0x30U) == 0x30U)
        {
            /* Both temperature and pressure ready */
            ret = spl06_read_multi(dev, SPL06_ADDR_PSR_B2, buf, 6);
            if (ret >= 0)
            {
                {
                    uint32_t adc_p_raw = (uint32_t)((uint32_t)buf[0] << 16U) | (uint32_t)((uint32_t)buf[1] << 8U) | (uint32_t)buf[2];
                    if ((adc_p_raw & 0x800000U) != 0U)
                    {
                        adc_p_raw = adc_p_raw | 0xFF000000U;
                    }
                    adc_p = (int32_t)adc_p_raw;
                }

                {
                    uint32_t adc_t_raw = (uint32_t)((uint32_t)buf[3] << 16U) | (uint32_t)((uint32_t)buf[4] << 8U) | (uint32_t)buf[5];
                    if ((adc_t_raw & 0x800000U) != 0U)
                    {
                        adc_t_raw = adc_t_raw | 0xFF000000U;
                    }
                    adc_t = (int32_t)adc_t_raw;
                }

                pspl06->adc_t = adc_t;

                if (pspl06->i32kt != 0)
                {
                    float t_raw_sc = (float)adc_t / (float)pspl06->i32kt;
                    temperature = ((float)pspl06->coef.c0 * 0.5f) + ((float)pspl06->coef.c1 * t_raw_sc);
                }

                if ((pspl06->i32kt != 0) && (pspl06->i32kp != 0))
                {
                    float f_tsc = (float)adc_t / (float)pspl06->i32kt;
                    float f_psc = (float)adc_p / (float)pspl06->i32kp;

                    float qua2 = (float)pspl06->coef.c10 + (f_psc * ((float)pspl06->coef.c20 + (f_psc * (float)pspl06->coef.c30)));
                    float qua3 = f_tsc * f_psc * ((float)pspl06->coef.c11 + (f_psc * (float)pspl06->coef.c21));

                    pressure = (float)pspl06->coef.c00 + (f_psc * qua2) + (f_tsc * (float)pspl06->coef.c01) + qua3;
                }

                report->temperature = temperature;
                report->pressure    = pressure;

                ret = (int32_t)sizeof(struct baro_report_s);
            }
        }
        else if ((status & 0x20U) == 0x20U)
        {
            /* Temperature only ready */
            ret = spl06_read_multi(dev, SPL06_ADDR_TMP_B2, buf, 3);
            if (ret >= 0)
            {
                {
                    uint32_t adc_t_raw = (uint32_t)((uint32_t)buf[0] << 16U) | (uint32_t)((uint32_t)buf[1] << 8U) | (uint32_t)buf[2];
                    if ((adc_t_raw & 0x800000U) != 0U)
                    {
                        adc_t_raw = adc_t_raw | 0xFF000000U;
                    }
                    adc_t = (int32_t)adc_t_raw;
                }

                pspl06->adc_t = adc_t;

                if (pspl06->i32kt != 0)
                {
                    float t_raw_sc = (float)adc_t / (float)pspl06->i32kt;
                    temperature = ((float)pspl06->coef.c0 * 0.5f) + ((float)pspl06->coef.c1 * t_raw_sc);
                }

                if ((temperature >= spl06_t_min) && (temperature <= spl06_t_max))
                {
                    report->temperature = temperature;
                    pspl06->adc_t_inited = 1U;
                    ret = (int32_t)sizeof(float);
                }
                else
                {
                    ret = 0;
                }
            }
        }
        else if ((status & 0x10U) == 0x10U)
        {
            /* Pressure only ready */
            ret = spl06_read_multi(dev, SPL06_ADDR_PSR_B2, buf, 3);
            if (ret >= 0)
            {
                {
                    uint32_t adc_p_raw = (uint32_t)((uint32_t)buf[0] << 16U) | (uint32_t)((uint32_t)buf[1] << 8U) | (uint32_t)buf[2];
                    if ((adc_p_raw & 0x800000U) != 0U)
                    {
                        adc_p_raw = adc_p_raw | 0xFF000000U;
                    }
                    adc_p = (int32_t)adc_p_raw;
                }

                adc_t = pspl06->adc_t;

                if (pspl06->i32kt != 0)
                {
                    float t_raw_sc = (float)adc_t / (float)pspl06->i32kt;
                    temperature = ((float)pspl06->coef.c0 * 0.5f) + ((float)pspl06->coef.c1 * t_raw_sc);
                }


                if ((pspl06->i32kt != 0) && (pspl06->i32kp != 0) && (pspl06->adc_t_inited == 1U))
                {
                    float f_tsc = (float)adc_t / (float)pspl06->i32kt;
                    float f_psc = (float)adc_p / (float)pspl06->i32kp;

                    float qua2 = (float)pspl06->coef.c10 + (f_psc * ((float)pspl06->coef.c20 + (f_psc * (float)pspl06->coef.c30)));
                    float qua3 = f_tsc * f_psc * ((float)pspl06->coef.c11 + (f_psc * (float)pspl06->coef.c21));

                    pressure = (float)pspl06->coef.c00 + (f_psc * qua2) + (f_tsc * (float)pspl06->coef.c01) + qua3;

                    if ((pressure >= spl06_p_min) && (pressure <= spl06_p_max))
                    {
                        report->temperature = temperature;
                        report->pressure = pressure;
                        ret = (int32_t)sizeof(struct baro_report_s);
                    }
                    else
                    {
                        ret = 0;
                    }
                }
                else
                {
                    ret = 0;
                }
            }
        }
        else
        {
            ret = 0;
        }
    }

    return ret;
}

int32_t spl06_spi_register(void)
{
    static struct lt_spi_dev_s spl06_lcl;
    static struct spl06_data_tag spl06_data_lcl;

    spl06_lcl.port      = 1;
    spl06_lcl.cs_id     = 2;
    spl06_lcl.cfg.mode  = (uint8_t)((uint8_t)LT_SPI_MODE_1 | (uint8_t)LT_SPI_MSB);
    spl06_lcl.cfg.speed = 2000000;
    spl06_lcl.cfg.width = 8;

    spl06_lcl.dev.init  = spl06_init;
    spl06_lcl.dev.open  = spl06_open;
    spl06_lcl.dev.read  = spl06_read;
    spl06_lcl.dev.write = NULL;
    spl06_lcl.dev.ioctl = NULL;
    spl06_lcl.dev.close = NULL;
    spl06_lcl.dev.priv_data = &spl06_data_lcl;

    return spi_device_register(&spl06_lcl, "spl06", (uint16_t)((uint16_t)O_RDWR | (uint16_t)LT_DEVICE_FLAG_STANDALONE));
}
