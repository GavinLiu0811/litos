#include "spi.h"
#include "litos.h"
#include "device_types.h"
#include "string.h"
#include <stdint.h>


/* Register addresses and constants */
enum {
    BMP280_I2C_ADDR = 0x76,
    BMP280_DEFAULT_CHIP_ID = 0x58,
    BMP280_FORCED_MODE = 0x01,
    BMP280_NORMAL_MODE = 0x03,
    BMP280_TEMPERATURE_CALIB_DIG_T1_LSB_REG = 0x88,
    BMP280_PRESSURE_TEMPERATURE_CALIB_DATA_LENGTH = 24,
    BMP280_DATA_FRAME_SIZE = 6,
    BMP280_OVERSAMP_SKIPPED = 0x00,
    BMP280_OVERSAMP_1X = 0x01,
    BMP280_OVERSAMP_2X = 0x02,
    BMP280_OVERSAMP_4X = 0x03,
    BMP280_OVERSAMP_8X = 0x04,
    BMP280_OVERSAMP_16X = 0x05,
    BMP280_T_STANDBY_0_5 = 0x00,
    BMP280_T_STANDBY_62_5 = 0x01,
    BMP280_T_STANDBY_125 = 0x02,
    BMP280_T_STANDBY_250 = 0x03,
    BMP280_T_STANDBY_500 = 0x04,
    BMP280_T_STANDBY_1000 = 0x05,
    BMP280_T_STANDBY_2000 = 0x06,
    BMP280_T_STANDBY_3000 = 0x07,
    BMP280_FILTER_COEF_OFF = 0x00,
    BMP280_FILTER_COEF_1 = 0x01,
    BMP280_FILTER_COEF_2 = 0x02,
    BMP280_FILTER_COEF_3 = 0x03,
    BMP280_FILTER_COEF_4 = 0x04,
    T_INIT_MAX = 20,
    T_MEASURE_PER_OSRS_MAX = 37,
    T_SETUP_PRESSURE_MAX = 10,
    BMP280_CHIP_ID_REG = 0xD0,
    BMP280_RST_REG = 0xE0,
    BMP280_STAT_REG = 0xF3,
    BMP280_CTRL_MEAS_REG = 0xF4,
    BMP280_CONFIG_REG = 0xF5,
    BMP280_PRESSURE_MSB_REG = 0xF7,
    BMP280_PRESSURE_LSB_REG = 0xF8,
    BMP280_PRESSURE_XLSB_REG = 0xF9,
    BMP280_TEMPERATURE_MSB_REG = 0xFA,
    BMP280_TEMPERATURE_LSB_REG = 0xFB,
    BMP280_TEMPERATURE_XLSB_REG = 0xFC,
    BMP280_PRESSURE_OSR = BMP280_OVERSAMP_8X,
    BMP280_TEMPERATURE_OSR = BMP280_OVERSAMP_2X,
    BMP280_FILTER_COEF = BMP280_FILTER_COEF_OFF,
    BMP280_T_STANDBY = BMP280_T_STANDBY_1000,
    BMP280_MODE_VAL = 0x53U,   /* (BMP280_PRESSURE_OSR << 2) | (BMP280_TEMPERATURE_OSR << 5) | BMP280_NORMAL_MODE */
    BMP280_CONFIG_VAL = 0xA0U, /* (BMP280_FILTER_COEF << 2) | (BMP280_T_STANDBY << 5) */
};

struct bmp280_calib_param_s {
    uint16_t dig_T1;
    int16_t  dig_T2;
    int16_t  dig_T3;
    uint16_t dig_P1;
    int16_t  dig_P2;
    int16_t  dig_P3;
    int16_t  dig_P4;
    int16_t  dig_P5;
    int16_t  dig_P6;
    int16_t  dig_P7;
    int16_t  dig_P8;
    int16_t  dig_P9;
    int32_t  t_fine;
};

struct bmp280_config_s {
    struct bmp280_calib_param_s calib;
};

static void bmp280_write_reg(struct lt_dev_s *dev,uint8_t reg,uint8_t dat)
{
    struct lt_spi_msg_s msg;
    uint8_t send_buffer[2];
    uint8_t recv_buffer[2];

    msg.recv_buffer = recv_buffer;
    msg.send_buffer = send_buffer;
    msg.length      = 2U;
    msg.cs_release  = 1U;
    msg.cs_take     = 1U;

    send_buffer[0] =  reg;
    send_buffer[1] = dat;

    (void)spi_transfer(dev,&msg);
}

static void bmp280_read_reg(struct lt_dev_s *dev,uint8_t reg,uint8_t *dat)
{
    struct lt_spi_msg_s msg;
    uint8_t send_buffer[2];
    uint8_t recv_buffer[2] = {0U, 0U};

    msg.recv_buffer = recv_buffer;
    msg.send_buffer = send_buffer;
    msg.length      = 2U;
    msg.cs_release  = 1U;
    msg.cs_take     = 1U;

    send_buffer[0] = (uint8_t)(0x80U | (uint32_t)reg);
    send_buffer[1] = 0x00U;
    (void)spi_transfer(dev,&msg);

    *dat = recv_buffer[1];
}

static void bmp280_read_multi(struct lt_dev_s *dev,uint8_t reg, uint8_t *buff, uint8_t num)
{
    uint8_t cmd = (uint8_t)(0x80U | (uint32_t)reg);
    struct lt_spi_msg_s msg;

    msg.recv_buffer = NULL;
    msg.send_buffer = &cmd;
    msg.length      = 1U;
    msg.cs_take     = 1U;
    msg.cs_release  = 0U;

    (void)spi_transfer(dev,&msg);

    msg.recv_buffer = buff;
    msg.send_buffer = NULL;
    msg.length      = (unsigned int)num;
    msg.cs_take     = 0U;
    msg.cs_release  = 1U;

    (void)spi_transfer(dev,&msg);
}

/* Forward declarations for externally linked functions */
int32_t bmp280_init(struct lt_dev_s *dev);
int32_t bmp280_open(struct lt_dev_s *dev, uint16_t oflag);
int32_t bmp280_close(struct lt_dev_s *dev);
int32_t bmp280_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos);
int32_t bmp280_write(struct lt_dev_s *dev, const void *buffer, int32_t size, int32_t pos);
int32_t bmp280_ioctl(struct lt_dev_s *dev, uint8_t cmd, void *args);
int32_t bmp280_register(void);

/* Forward declarations for internal functions */
static float bmp280_compensate_T(struct bmp280_calib_param_s *calib, int32_t adc_T);
static float bmp280_compensate_P(struct bmp280_calib_param_s *calib, int32_t adc_P);

static struct bmp280_config_s *bmp280_priv_data_to_config(void *priv_data)
{
    struct bmp280_config_s *config;
    (void)memcpy(&config, &priv_data, sizeof(config));
    return config;
}

static struct baro_report_s *bmp280_buffer_to_report(void *buffer)
{
    struct baro_report_s *report;
    (void)memcpy(&report, &buffer, sizeof(report));
    return report;
}

int32_t bmp280_init(struct lt_dev_s *dev)
{
    int32_t ret = 0;
    uint8_t bmp280_chip_id;
    struct bmp280_config_s *config;

    config = bmp280_priv_data_to_config(dev->priv_data);

    (void)bmp280_write_reg(dev, BMP280_RST_REG, 0xB6U);

    lt_msleep(200U);

    bmp280_read_reg(dev, BMP280_CHIP_ID_REG, &bmp280_chip_id);
    if(bmp280_chip_id != BMP280_DEFAULT_CHIP_ID){
        ret = -1;
    }else{
        (void)bmp280_read_multi(dev, BMP280_TEMPERATURE_CALIB_DIG_T1_LSB_REG, (uint8_t *)&config->calib, (uint8_t)24);

        (void)bmp280_write_reg(dev, BMP280_CTRL_MEAS_REG, (uint8_t)BMP280_MODE_VAL);
        (void)bmp280_write_reg(dev, BMP280_CONFIG_REG, (uint8_t)BMP280_CONFIG_VAL);

        lt_msleep(200U);
    }

    return ret;
}

static float bmp280_compensate_T(struct bmp280_calib_param_s *calib, int32_t adc_T)
{
    int32_t var1;
    int32_t var2;
    int32_t T;

    /* cppcheck-suppress misra-c2012-10.1 */
    var1 = ((((adc_T >> 3) - ((int32_t)calib->dig_T1 << 1))) * ((int32_t)calib->dig_T2)) >> 11;
    /* cppcheck-suppress misra-c2012-10.1 */
    var2  = (((((adc_T >> 4) - ((int32_t)calib->dig_T1)) * ((adc_T >> 4) - ((int32_t)calib->dig_T1))) >> 12) * ((int32_t)calib->dig_T3)) >> 14;
    calib->t_fine = var1 + var2;
    T = (calib->t_fine * 5 + 128) >> 8;

    return (float)T / 100.0f;
}

static float bmp280_compensate_P(struct bmp280_calib_param_s *calib,int32_t adc_P)
{
    int64_t var1;
    int64_t var2;
    int64_t p;
    float ret = 0.0f;
    var1 = ((int64_t)calib->t_fine) - 128000;
    var2 = var1 * var1 * (int64_t)calib->dig_P6;
    /* cppcheck-suppress misra-c2012-10.1 */
    var2 = var2 + ((var1 * (int64_t)calib->dig_P5) << 17);
    /* cppcheck-suppress misra-c2012-10.1 */
    var2 = var2 + (((int64_t)calib->dig_P4) << 35);
    /* cppcheck-suppress misra-c2012-10.1 */
    var1 = ((var1 * var1 * (int64_t)calib->dig_P3) >> 8) + ((var1 * (int64_t)calib->dig_P2) << 12);
    /* cppcheck-suppress misra-c2012-10.1 */
    var1 = (((((int64_t)1) << 47) + var1)) * ((int64_t)calib->dig_P1) >> 33;
    if (var1 != 0) {
        p = (int64_t)1048576 - (int64_t)adc_P;
        /* cppcheck-suppress misra-c2012-10.1 */
        p = (((p << 31) - var2) * 3125) / var1;
        /* cppcheck-suppress misra-c2012-10.1 */
        var1 = (((int64_t)calib->dig_P9) * (p >> 13) * (p >> 13)) >> 25;
        /* cppcheck-suppress misra-c2012-10.1 */
        var2 = (((int64_t)calib->dig_P8) * p) >> 19;
        /* cppcheck-suppress misra-c2012-10.1 */
        p = ((p + var1 + var2) >> 8) + (((int64_t)calib->dig_P7) << 4);
        ret = (float)p / 256.0f;
    }
    return ret;
}

int32_t bmp280_open(struct lt_dev_s *dev, uint16_t oflag)
{
    (void)dev;
    (void)oflag;
    return 0;
}

int32_t bmp280_close(struct lt_dev_s *dev)
{
    (void)dev;
    return 0;
}

int32_t bmp280_read(struct lt_dev_s *dev, void *buffer, int32_t size,int32_t pos)
{
    int32_t ret = 0;
    struct baro_report_s *report;
    struct bmp280_config_s *config;
    uint8_t data[BMP280_DATA_FRAME_SIZE];
    int32_t press;
    int32_t temp;
    uint8_t status;

    report = bmp280_buffer_to_report(buffer);
    config = bmp280_priv_data_to_config(dev->priv_data);

    (void)pos;

    if(size >= (int32_t)sizeof(struct baro_report_s)){
        bmp280_read_reg(dev, BMP280_STAT_REG, &status);

        if((status & 0x04U) == 0U){
            (void)bmp280_read_multi(dev, BMP280_PRESSURE_MSB_REG, data, BMP280_DATA_FRAME_SIZE);
            {
                uint32_t press_raw = (((uint32_t)(data[0])) << 12U) | (((uint32_t)(data[1])) << 4U) | ((uint32_t)(data[2]) >> 4U);
                press = (int32_t)press_raw;
            }
            {
                uint32_t temp_raw = (((uint32_t)(data[3])) << 12U) | (((uint32_t)(data[4])) << 4U) | ((uint32_t)(data[5]) >> 4U);
                temp = (int32_t)temp_raw;
            }

            report->pressure    = bmp280_compensate_P(&config->calib,press);
            report->temperature = bmp280_compensate_T(&config->calib,temp);
            ret = size;
        }
    }

    return ret;
}

int32_t bmp280_write(struct lt_dev_s *dev, const void *buffer, int32_t size,int32_t pos)
{
    (void)dev;
    (void)buffer;
    (void)size;
    (void)pos;
    return 0;
}

int32_t bmp280_ioctl(struct lt_dev_s *dev, uint8_t cmd, void *args)
{
    (void)dev;
    (void)cmd;
    (void)args;
    return 0;
}

/* cppcheck-suppress misra-c2012-8.7 */
int32_t bmp280_register(void)
{
    static struct lt_spi_dev_s         bmp280_spi;
    static struct bmp280_config_s   bmp280_config;

    bmp280_spi.port       = 1;
    bmp280_spi.cs_id      = 2;

    bmp280_spi.cfg.speed  = 1000000;
    bmp280_spi.cfg.mode   = (uint8_t)((uint8_t)LT_SPI_MODE_0 | (uint8_t)LT_SPI_MSB);
    bmp280_spi.cfg.width  = 8;

    bmp280_spi.dev.init   = bmp280_init;
    bmp280_spi.dev.open   = bmp280_open;
    bmp280_spi.dev.close  = bmp280_close;
    bmp280_spi.dev.write  = bmp280_write;
    bmp280_spi.dev.read   = bmp280_read;
    bmp280_spi.dev.ioctl  = bmp280_ioctl;
    bmp280_spi.dev.priv_data = &bmp280_config;

    /* cppcheck-suppress misra-c2012-10.4 */
    return spi_device_register(&bmp280_spi, "bmp280",
            (uint16_t)((uint16_t)O_RDWR | (uint16_t)LT_DEVICE_FLAG_STANDALONE));
}
