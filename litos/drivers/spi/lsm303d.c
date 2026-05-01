#include "spi.h"
#include "device_types.h"

/* Register addresses and constants */
#pragma cppcheck_suppress misra-c2012-2.5, misra-c2012-8.9
static const uint8_t ADDR_WHO_AM_I = 0x0FU;
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t ADDR_OUT_TEMP_L = 0x05U;
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t ADDR_STATUS_A = 0x27U;
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t ADDR_CTRL_REG0 = 0x1FU;
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t ADDR_CTRL_REG1 = 0x20U;
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t ADDR_CTRL_REG2 = 0x21U;
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t ADDR_CTRL_REG3 = 0x22U;
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t ADDR_CTRL_REG4 = 0x23U;
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t ADDR_CTRL_REG5 = 0x24U;
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t ADDR_CTRL_REG6 = 0x25U;
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t ADDR_CTRL_REG7 = 0x26U;
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG_STATUS_A_NEW_ZYXADA = 0x08U;
/* cppcheck-suppress misra-c2012-2.5 */
static const int LSM303D_ACCEL_DEFAULT_RANGE_G = 16;
/* cppcheck-suppress misra-c2012-2.5 */
static const int LSM303D_ACCEL_DEFAULT_RATE = 800;
/* cppcheck-suppress misra-c2012-2.5 */
static const int LSM303D_ACCEL_DEFAULT_ONCHIP_FILTER_FREQ = 50;
/* cppcheck-suppress misra-c2012-2.5 */
static const int LSM303D_MAG_DEFAULT_RANGE_GA = 2;
/* cppcheck-suppress misra-c2012-2.5 */
static const int LSM303D_MAG_DEFAULT_RATE = 100;

/* Bit definitions */
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG1_RATE_BITS_A        = ((1U<<7U) | (1U<<6U) | (1U<<5U) | (1U<<4U));
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG1_POWERDOWN_A        = (1U<<4U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG1_RATE_3_125HZ_A     = (1U<<4U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG1_RATE_6_25HZ_A      = (1U<<5U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG1_RATE_12_5HZ_A      = ((1U<<5U) | (1U<<4U));
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG1_RATE_25HZ_A        = (1U<<6U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG1_RATE_50HZ_A        = ((1U<<6U) | (1U<<4U));
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG1_RATE_100HZ_A       = ((1U<<6U) | (1U<<5U));
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG1_RATE_200HZ_A       = ((1U<<6U) | (1U<<5U) | (1U<<4U));
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG1_RATE_400HZ_A       = ((1U<<7U) | (1U<<5U) | (1U<<4U));  /* cppcheck-suppress badBitmaskCheck */
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG1_RATE_800HZ_A       = ((1U<<7U) | (1U<<5U) | (1U<<4U));  /* cppcheck-suppress badBitmaskCheck */
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG1_RATE_1600HZ_A      = ((1U<<7U) | (1U<<5U));
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG1_BDU_UPDATE         = (1U<<3U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG1_Z_ENABLE_A         = (1U<<2U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG1_Y_ENABLE_A         = (1U<<1U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG1_X_ENABLE_A         = (1U<<0U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG2_ANTIALIAS_FILTER_BW_BITS_A = ((1U<<7U) | (1U<<6U));
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG2_AA_FILTER_BW_773HZ_A = (0U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG2_AA_FILTER_BW_194HZ_A = (1U<<6U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG2_AA_FILTER_BW_362HZ_A = (1U<<7U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG2_AA_FILTER_BW_50HZ_A = ((1U<<7U) | (1U<<6U));
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG2_FULL_SCALE_BITS_A  = ((1U<<5U) | (1U<<4U) | (1U<<3U));
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG2_FULL_SCALE_2G_A    = (0U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG2_FULL_SCALE_4G_A    = (1U<<3U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG2_FULL_SCALE_6G_A    = (1U<<4U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG2_FULL_SCALE_8G_A    = ((1U<<4U) | (1U<<3U));
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG2_FULL_SCALE_16G_A   = (1U<<5U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG5_ENABLE_T           = (1U<<7U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG5_RES_HIGH_M         = ((1U<<6U) | (1U<<5U));
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG5_RES_LOW_M          = (0U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG5_RATE_BITS_M        = ((1U<<4U) | (1U<<3U) | (1U<<2U));
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG5_RATE_3_125HZ_M     = (0U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG5_RATE_6_25HZ_M      = (1U<<2U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG5_RATE_12_5HZ_M      = (1U<<3U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG5_RATE_25HZ_M        = ((1U<<3U) | (1U<<2U));
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG5_RATE_50HZ_M        = (1U<<4U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG5_RATE_100HZ_M       = ((1U<<4U) | (1U<<2U));
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG5_RATE_DO_NOT_USE_M  = ((1U<<4U) | (1U<<3U));
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG6_FULL_SCALE_BITS_M  = ((1U<<6U) | (1U<<5U));
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG6_FULL_SCALE_2GA_M   = (0U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG6_FULL_SCALE_4GA_M   = (1U<<5U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG6_FULL_SCALE_8GA_M   = (1U<<6U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG6_FULL_SCALE_12GA_M  = ((1U<<6U) | (1U<<5U));
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t REG7_CONT_MODE_M        = (0U);

#pragma cppcheck_suppress misra-c2012-2.5, misra-c2012-8.9
static const uint8_t LSM303D_WHO_I_AM        = 0x49U;

/* Forward declarations */
void lsm303d_register(void);

static void lsm303d_write_reg(struct lt_dev_s *dev,uint8_t reg,uint8_t dat);
static void lsm303d_read_reg(struct lt_dev_s *dev,uint8_t reg,uint8_t *dat);
static void lsm303d_read_multi(struct lt_dev_s *dev,uint8_t reg, uint8_t *buff, uint8_t num);

/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t DIR_READ    = (1U << 7U);
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t DIR_WRITE   = 0U;
/* cppcheck-suppress misra-c2012-2.5 */
static const uint8_t ADDR_INCREMENT = (1U << 6U);

static void lsm303d_write_reg(struct lt_dev_s *dev,uint8_t reg,uint8_t dat)
{
    struct lt_spi_msg_s msg;
    uint8_t send_buffer[2];
    uint8_t recv_buffer[2];

    msg.recv_buffer = recv_buffer;
    msg.send_buffer = send_buffer;
    msg.length      = 2;
    msg.cs_release  = 1;
    msg.cs_take     = 1;

    send_buffer[0] =  reg;
    send_buffer[1] = dat;

    (void)spi_transfer(dev,&msg);
}

static void lsm303d_read_reg(struct lt_dev_s *dev,uint8_t reg,uint8_t *dat)
{
    struct lt_spi_msg_s msg;
    uint8_t send_buffer[2];
    uint8_t recv_buffer[2];

    msg.recv_buffer = recv_buffer;
    msg.send_buffer = send_buffer;
    msg.length      = 2;
    msg.cs_release  = 1;
    msg.cs_take     = 1;

    send_buffer[0] = (uint8_t)(0x80U | (uint32_t)reg);
    send_buffer[1] = 0x00U;
    (void)spi_transfer(dev,&msg);

    *dat = recv_buffer[1];
}

static void lsm303d_read_multi(struct lt_dev_s *dev,uint8_t reg, uint8_t *buff, uint8_t num)
{
    uint8_t cmd = (uint8_t)(0x80U | (uint32_t)reg);
    struct lt_spi_msg_s msg;

    msg.recv_buffer = NULL;
    msg.send_buffer = &cmd;
    msg.length      = 1;
    msg.cs_take     = 1;
    msg.cs_release  = 0;

    (void)spi_transfer(dev,&msg);

    msg.recv_buffer = buff;
    msg.send_buffer = NULL;
    msg.length      = num;
    msg.cs_take     = 0;
    msg.cs_release  = 1;

    (void)spi_transfer(dev,&msg);
}

static int lsm303d_init(struct lt_dev_s *dev)
{
    uint8_t reg_val;
    int ret = 0;

    lsm303d_read_reg(dev,ADDR_WHO_AM_I,&reg_val);

    if(LSM303D_WHO_I_AM != reg_val){
        ret = -1;
    }

    return ret;
}
static int lsm303d_open(struct lt_dev_s *dev, uint16_t oflag)
{
    (void)dev;
    (void)oflag;
    return 0;
}

static int lsm303d_close(struct lt_dev_s *dev)
{
    (void)dev;
    return 0;
}

static int lsm303d_read(struct lt_dev_s *dev, void *buffer, int size,int pos)
{
    (void)dev;
    (void)buffer;
    (void)pos;
    return size;
}

#pragma cppcheck_suppress misra-c2012-8.9
static struct lt_spi_dev_s lsm303d_spi;

#pragma cppcheck_suppress misra-c2012-8.7
void lsm303d_register(void)
{
    lsm303d_spi.port       = 0;
    lsm303d_spi.cs_id      = 3;
    lsm303d_spi.cfg.speed  = 2000000;
    lsm303d_spi.cfg.mode   = (int)((int)LT_SPI_MODE_2 | (int)LT_SPI_MSB);
    lsm303d_spi.cfg.width  = 8;

    lsm303d_spi.dev.init  = lsm303d_init;
    lsm303d_spi.dev.open  = lsm303d_open;
    lsm303d_spi.dev.close = lsm303d_close;
    lsm303d_spi.dev.read  = lsm303d_read;

    /* cppcheck-suppress misra-c2012-7.4 */
    (void)spi_device_register(&lsm303d_spi,"lsm303d",(uint16_t)((uint16_t)O_RDONLY | (uint16_t)LT_DEVICE_FLAG_STANDALONE));
}
