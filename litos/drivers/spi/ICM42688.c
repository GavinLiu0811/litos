// ICM-42688 driver adapted from ICM-40609D base
#include "spi.h"
#include "device_types.h"
#include "litos.h"
#include "string.h"

enum { ICM_42688_WHOAMI_VALUE = 0x47U };

enum {
    ICM_BANK0_REG_DEVICE_CONFIG            = 0x11U,
    ICM_BANK0_REG_PWR_MGMT0                = 0x4EU,
    ICM_BANK0_REG_GYRO_CONFIG0             = 0x4FU,
    ICM_BANK0_REG_ACCEL_CONFIG0            = 0x50U,
    ICM_BANK0_REG_DEVICE_FIFO_CONFIG       = 0x16U,
    ICM_BANK0_REG_DEVICE_FIFO_CONFIG1      = 0x5FU,
    ICM_BANK0_REG_DEVICE_FIFO_COUNTH       = 0x2EU,
    ICM_BANK0_REG_DEVICE_FIFO_COUNTL       = 0x2FU,
    ICM_BANK0_REG_DEVICE_FIFO_DATA         = 0x30U,
    ICM_BANK0_REG_DEVICE_WHO_AM_I          = 0x75U,
    ICM_BANK0_REG_DEVICE_SIGNAL_PATH_RESET = 0x4BU,
    ICM_BANK0_REG_DEVICE_INT_STATUS        = 0x2DU
};

enum {
    ICM_INT_STATUS_BIT_FIFO_FULL_INT = 0x02U,
    ICM_FIFO_SIZE = 2048
};

struct imu_config_s {
    float acc_range;
    float gyro_range;
    float acc_scale;
    float gyro_scale;
};

struct __attribute__((packed)) icm_fifo_packet_s {
    uint8_t FIFO_Header;
    uint8_t ACCEL_DATA_X1;
    uint8_t ACCEL_DATA_X0;
    uint8_t ACCEL_DATA_Y1;
    uint8_t ACCEL_DATA_Y0;
    uint8_t ACCEL_DATA_Z1;
    uint8_t ACCEL_DATA_Z0;
    uint8_t GYRO_DATA_X1;
    uint8_t GYRO_DATA_X0;
    uint8_t GYRO_DATA_Y1;
    uint8_t GYRO_DATA_Y0;
    uint8_t GYRO_DATA_Z1;
    uint8_t GYRO_DATA_Z0;
    uint8_t temperature;
    uint8_t Timestamp_H;
    uint8_t Timestamp_L;
};

struct __attribute__((packed)) icm_fifo_buffer_s {
    struct icm_fifo_packet_s packets[ICM_FIFO_SIZE / sizeof(struct icm_fifo_packet_s)];
};

#pragma cppcheck_suppress misra-c2012-8.4
static struct icm_fifo_buffer_s icm_fifo_data;

/* Forward declarations */
static void icm_42688_register_write(struct lt_dev_s *dev, uint8_t reg, uint8_t val);
static void icm_42688_register_read(struct lt_dev_s *dev, uint8_t reg, uint8_t *val);
static void icm_42688_multibytes_read(struct lt_dev_s *dev, uint8_t reg, uint8_t *buff, int32_t num);
static int32_t icm_42688_init(struct lt_dev_s *dev);
static int32_t icm_42688_open(struct lt_dev_s *dev, uint16_t oflag);
static int32_t icm_42688_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos);
void icm42688_register(void);

static void icm_42688_register_write(struct lt_dev_s *dev, uint8_t reg, uint8_t val)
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

    (void)spi_transfer(dev, &msg);
}

static void icm_42688_register_read(struct lt_dev_s *dev, uint8_t reg, uint8_t *val)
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

    *val = recv_buffer[1];
}

static void icm_42688_multibytes_read(struct lt_dev_s *dev, uint8_t reg, uint8_t *buff, int32_t num)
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

static int32_t icm_42688_init(struct lt_dev_s *dev)
{
    int32_t ret = -1;
    uint8_t val = 0U;

    icm_42688_register_write(dev, (uint8_t)ICM_BANK0_REG_DEVICE_CONFIG, 0x01U);
    lt_msleep(20);
    icm_42688_register_read(dev, (uint8_t)ICM_BANK0_REG_DEVICE_WHO_AM_I, &val);
    if (val == (uint8_t)ICM_42688_WHOAMI_VALUE) {
        icm_42688_register_write(dev, (uint8_t)ICM_BANK0_REG_PWR_MGMT0, 0x0FU); /* Enable Gyroscope and Accelerometer */
        icm_42688_register_write(dev, (uint8_t)ICM_BANK0_REG_GYRO_CONFIG0, 0x06U); /* Gyro ODR to 1KHz */
        icm_42688_register_write(dev, (uint8_t)ICM_BANK0_REG_ACCEL_CONFIG0, 0x06U); /* ACC ODR to 1KHz */
        icm_42688_register_write(dev, (uint8_t)ICM_BANK0_REG_DEVICE_FIFO_CONFIG, 0x40U); /* Stream-to-FIFO Mode */
        icm_42688_register_write(dev, (uint8_t)ICM_BANK0_REG_DEVICE_FIFO_CONFIG1, 0x07U); /* Enable All sensors to FIFO */
        ret = 0;
    }
    return ret;
}

static int32_t icm_42688_open(struct lt_dev_s *dev, uint16_t oflag)
{
    uint8_t val;
    (void)oflag;

    icm_42688_register_read(dev, (uint8_t)ICM_BANK0_REG_DEVICE_SIGNAL_PATH_RESET, &val);
    val = (uint8_t)(val | 0x02U);
    icm_42688_register_write(dev, (uint8_t)ICM_BANK0_REG_DEVICE_SIGNAL_PATH_RESET, val);
    return 0;
}

static int32_t icm_42688_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos)
{
    int32_t i;
    int32_t valided_samples = 0;
    int32_t samples;
    void *pdata;
    void *vbuf;
    struct imu_config_s *config;
    struct imu_report_s *report;
    int16_t temp;
    int32_t ret = 0;

    (void)pos;

    if (size < (int32_t)sizeof(struct imu_report_s)) {
        ret = -1;
    } else {
        (void)memset(buffer, 0x00, (size_t)size);

        {
            uint8_t fifo_count_buf[2];
            icm_42688_multibytes_read(dev, (uint8_t)ICM_BANK0_REG_DEVICE_FIFO_COUNTH, fifo_count_buf, 2);
            uint32_t fifo_u32 = ((uint32_t)fifo_count_buf[0] << 8U) | (uint32_t)fifo_count_buf[1];
            int32_t fifo_bytes = (int32_t)fifo_u32;
            samples = fifo_bytes / (int32_t)sizeof(struct icm_fifo_packet_s);

            icm_42688_multibytes_read(dev, (uint8_t)ICM_BANK0_REG_DEVICE_FIFO_DATA, (uint8_t *)&icm_fifo_data, fifo_bytes);

            vbuf = buffer;
#pragma cppcheck_suppress misra-c2012-11.5
            report = (struct imu_report_s *)vbuf;
            pdata = dev->priv_data;
#pragma cppcheck_suppress misra-c2012-11.5
            config = (struct imu_config_s *)pdata;

            for (i = 0; i < samples; i++) {
                if (((uint8_t)(icm_fifo_data.packets[i].FIFO_Header & 0x80U)) == 0U) {
                    valided_samples++;
                    { uint16_t tmp = ((uint16_t)icm_fifo_data.packets[i].ACCEL_DATA_X1 << 8U) | (uint16_t)icm_fifo_data.packets[i].ACCEL_DATA_X0; temp = (int16_t)(int32_t)tmp; }
                    report->acc.data[0] += config->acc_scale * (float)(temp);
                    { uint16_t tmp = ((uint16_t)icm_fifo_data.packets[i].ACCEL_DATA_Y1 << 8U) | (uint16_t)icm_fifo_data.packets[i].ACCEL_DATA_Y0; temp = (int16_t)(int32_t)tmp; }
                    report->acc.data[1] += config->acc_scale * (float)(temp);
                    { uint16_t tmp = ((uint16_t)icm_fifo_data.packets[i].ACCEL_DATA_Z1 << 8U) | (uint16_t)icm_fifo_data.packets[i].ACCEL_DATA_Z0; temp = (int16_t)(int32_t)tmp; }
                    report->acc.data[2] += config->acc_scale * (float)(temp);
                    { uint16_t tmp = ((uint16_t)icm_fifo_data.packets[i].GYRO_DATA_X1 << 8U) | (uint16_t)icm_fifo_data.packets[i].GYRO_DATA_X0; temp = (int16_t)(int32_t)tmp; }
                    report->gyro.data[0] += config->gyro_scale * (float)(temp);
                    { uint16_t tmp = ((uint16_t)icm_fifo_data.packets[i].GYRO_DATA_Y1 << 8U) | (uint16_t)icm_fifo_data.packets[i].GYRO_DATA_Y0; temp = (int16_t)(int32_t)tmp; }
                    report->gyro.data[1] += config->gyro_scale * (float)(temp);
                    { uint16_t tmp = ((uint16_t)icm_fifo_data.packets[i].GYRO_DATA_Z1 << 8U) | (uint16_t)icm_fifo_data.packets[i].GYRO_DATA_Z0; temp = (int16_t)(int32_t)tmp; }
                    report->gyro.data[2] += config->gyro_scale * (float)(temp);
                    report->acc.temperature += ((float)((int8_t)(icm_fifo_data.packets[i].temperature)) * 0.5f) + 25.0f;
                }
            }
        }

        if (valided_samples > 0) {
            for (i = 0; i < 3; i++) {
                report->acc.data[i] /= (float)valided_samples;
                report->gyro.data[i] /= (float)valided_samples;
            }
            report->acc.temperature /= (float)valided_samples;
            report->gyro.temperature = report->acc.temperature;
            ret = (int32_t)sizeof(struct imu_report_s);
        }
    }
    return ret;
}

#pragma cppcheck_suppress misra-c2012-8.4
static struct lt_spi_dev_s icm42688_spi_dev;
#pragma cppcheck_suppress misra-c2012-8.4
static struct imu_config_s icm42688_config;

#pragma cppcheck_suppress misra-c2012-8.7
void icm42688_register(void)
{
    icm42688_spi_dev.port = 1U;
    icm42688_spi_dev.cs_id = 1U;
    icm42688_spi_dev.cfg.mode = (int)((int)LT_SPI_MODE_3 | (int)LT_SPI_MSB);
    icm42688_spi_dev.cfg.speed = 8000000; /* 8Mbps */
    icm42688_spi_dev.cfg.width = 8;

    icm42688_spi_dev.dev.init = icm_42688_init;
    icm42688_spi_dev.dev.open = icm_42688_open;
    icm42688_spi_dev.dev.read = icm_42688_read;

    icm42688_config.acc_range = 16.0f;
    icm42688_config.gyro_range = 2000.0f;
    icm42688_config.acc_scale = (float)(icm42688_config.acc_range * 9.8f / 32767.0f);
    icm42688_config.gyro_scale = (float)(icm42688_config.gyro_range / 57.3f / 32767.0f);

    icm42688_spi_dev.dev.priv_data = &icm42688_config;
    (void)spi_device_register(&icm42688_spi_dev, "icm42688", O_RDONLY);
}
