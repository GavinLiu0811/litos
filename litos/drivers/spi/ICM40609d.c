#include "spi.h"
#include "device_types.h"
#include "litos.h"
#include "string.h"

/* WHOAMI */
enum {
    ICM_40609D_WHOAMI_VALUE = 0x3BU
};

/* Temperature */
static const float TEMPERATURE_SENSITIVITY = 132.48f;
static const float TEMPERATURE_OFFSET = 25.0f;

/* Register addresses */
enum {
    ICM_BANK0_REG_DEVICE_CONFIG               = 0x11U,
    ICM_BANK0_REG_DEVICE_INT_CONFIG           = 0x14U,
    ICM_BANK0_REG_DEVICE_FIFO_CONFIG          = 0x16U,
    ICM_BANK0_REG_DEVICE_TEMP_DATA1           = 0x1DU,
    ICM_BANK0_REG_DEVICE_TEMP_DATA0           = 0x1EU,
    ICM_BANK0_REG_DEVICE_INT_STATUS           = 0x2DU,
    ICM_BANK0_REG_DEVICE_FIFO_COUNTH          = 0x2EU,
    ICM_BANK0_REG_DEVICE_FIFO_COUNTL          = 0x2FU,
    ICM_BANK0_REG_DEVICE_FIFO_DATA            = 0x30U,
    ICM_BANK0_REG_DEVICE_SIGNAL_PATH_RESET    = 0x4BU,
    ICM_BANK0_REG_DEVICE_INTF_CONFIG0         = 0x4CU,
    ICM_BANK0_REG_DEVICE_PWR_MGMT0            = 0x4EU,
    ICM_BANK0_REG_DEVICE_GYRO_CONFIG0         = 0x4FU,
    ICM_BANK0_REG_DEVICE_ACCEL_CONFIG0        = 0x50U,
    ICM_BANK0_REG_DEVICE_FIFO_CONFIG1         = 0x5FU,
    ICM_BANK0_REG_DEVICE_FIFO_CONFIG2         = 0x60U,
    ICM_BANK0_REG_DEVICE_FIFO_CONFIG3         = 0x61U,
    ICM_BANK0_REG_DEVICE_INT_CONFIG0          = 0x63U,
    ICM_BANK0_REG_DEVICE_INT_SOURCE0          = 0x65U,
    ICM_BANK0_REG_DEVICE_WHO_AM_I             = 0x75U,
    ICM_BANK0_REG_DEVICE_REG_BANK_SEL         = 0x76U
};

/* Gyro full scale */
enum {
    ICM_GYRO_FS_2000DPS  = 0x00U,
    ICM_GYRO_FS_1000DPS  = 0x20U,
    ICM_GYRO_FS_500DPS   = 0x40U,
    ICM_GYRO_FS_250DPS   = 0x60U,
    ICM_GYRO_FS_125DPS   = 0x80U,
    ICM_GYRO_FS_62_5DPS  = 0xA0U,
    ICM_GYRO_FS_31_25DPS = 0xC0U,
    ICM_GYRO_FS_15_625DPS = 0xE0U
};

/* Gyro ODR */
enum {
    ICM_GYRO_ODR_32KHZ    = 0x01U,
    ICM_GYRO_ODR_16KHZ    = 0x02U,
    ICM_GYRO_ODR_8KHZ     = 0x03U,
    ICM_GYRO_ODR_4KHZ     = 0x04U,
    ICM_GYRO_ODR_2KHZ     = 0x05U,
    ICM_GYRO_ODR_1KHZ     = 0x06U,
    ICM_GYRO_ODR_500HZ    = 0x0FU,
    ICM_GYRO_ODR_200HZ    = 0x07U,
    ICM_GYRO_ODR_100HZ    = 0x08U,
    ICM_GYRO_ODR_50HZ     = 0x09U,
    ICM_GYRO_ODR_25HZ     = 0x0AU,
    ICM_GYRO_ODR_12_5HZ   = 0x0BU
};

/* Accel full scale */
enum {
    ICM_ACC_FS_32G  = 0x00U,
    ICM_ACC_FS_16G  = 0x20U,
    ICM_ACC_FS_8G   = 0x40U,
    ICM_ACC_FS_4G   = 0x60U
};

/* Accel ODR */
enum {
    ICM_ACC_ODR_32KHZ     = 0x01U,
    ICM_ACC_ODR_16KHZ     = 0x02U,
    ICM_ACC_ODR_8KHZ      = 0x03U,
    ICM_ACC_ODR_4KHZ      = 0x04U,
    ICM_ACC_ODR_2KHZ      = 0x05U,
    ICM_ACC_ODR_1KHZ      = 0x06U,
    ICM_ACC_ODR_500HZ     = 0x0FU,
    ICM_ACC_ODR_200HZ     = 0x07U,
    ICM_ACC_ODR_100HZ     = 0x08U,
    ICM_ACC_ODR_50HZ      = 0x09U,
    ICM_ACC_ODR_25HZ      = 0x0AU,
    ICM_ACC_ODR_12_5HZ    = 0x0BU,
    ICM_ACC_ODR_6_25HZ    = 0x0CU,
    ICM_ACC_ODR_3_125HZ   = 0x0DU,
    ICM_ACC_ODR_1_5625HZ  = 0x0EU
};

/* Temp filter BW */
enum {
    TEMP_FILTER_BW_4KHZ   = 0x00U,
    TEMP_FILTER_BW_170HZ  = 0x02U,
    TEMP_FILTER_BW_82HZ   = 0x04U,
    TEMP_FILTER_BW_40HZ   = 0x06U,
    TEMP_FILTER_BW_20HZ   = 0x08U,
    TEMP_FILTER_BW_10HZ   = 0x0AU,
    TEMP_FILTER_BW_5HZ    = 0x0BU
};

/* Gyro UI filter order */
enum {
    ICM_GYRO_UI_FILTER_1ORD = 0x00U,
    ICM_GYRO_UI_FILTER_2ORD = 0x04U,
    ICM_GYRO_UI_FILTER_3ORD = 0x08U,
    ICM_GYRO_DEC2_M2_1ORD   = 0x00U,
    ICM_GYRO_DEC2_M2_2ORD   = 0x01U,
    ICM_GYRO_DEC2_M2_3ORD   = 0x02U
};

/* Accel UI filter order */
enum {
    ICM_ACC_UI_FILTER_1ORD = 0x00U,
    ICM_ACC_UI_FILTER_2ORD = 0x08U,
    ICM_ACC_UI_FILTER_3ORD = 0x18U,
    ICM_ACC_DEC2_M2_1ORD   = 0x00U,
    ICM_ACC_DEC2_M2_2ORD   = 0x01U,
    ICM_ACC_DEC2_M2_3ORD   = 0x02U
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

/* Packet 3 */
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
    uint8_t timestamp_l;
    uint8_t timestamp_h;
};

struct __attribute__((packed)) icm_fifo_buffer_s {
    uint8_t int_status;
    uint8_t fifo_count_h;
    uint8_t fifo_count_l;
    struct icm_fifo_packet_s packets[ICM_FIFO_SIZE / sizeof(struct icm_fifo_packet_s)];
};

/* Forward declarations */
static void icm_40609D_register_write(struct lt_dev_s *dev, uint8_t reg, uint8_t val);
static void icm_40609D_register_read(struct lt_dev_s *dev, uint8_t reg, uint8_t *val);
static void icm_40609D_multibytes_read(struct lt_dev_s *dev, uint8_t reg, uint8_t *buff, int num);
static uint16_t icm_40609D_FIFO_read_count(struct lt_dev_s *dev);
static void icm_40609D_FIFO_reset(struct lt_dev_s *dev);
static int icm_40609D_FIFO_read(struct lt_dev_s *dev, struct icm_fifo_buffer_s *buffer, uint16_t samples);
static int icm_40609d_init(struct lt_dev_s *dev);
static int icm_40609d_open(struct lt_dev_s *dev, uint16_t oflag);
static int icm_40609d_read(struct lt_dev_s *dev, void *buffer, int size, int pos);

/* External function prototypes */
void icm40609d_register(void);

static struct imu_report_s *icm40609d_buffer_to_report(void *buffer)
{
    struct imu_report_s *report;
    (void)memcpy(&report, &buffer, sizeof(report));
    return report;
}

static struct imu_config_s *icm40609d_priv_data_to_config(void *priv_data)
{
    struct imu_config_s *config;
    (void)memcpy(&config, &priv_data, sizeof(config));
    return config;
}

static void icm_40609D_configure_accel(struct lt_dev_s *dev, uint32_t range)
{
    (void)dev;
    (void)range;
}

static void icm_40609D_configure_gyro(struct lt_dev_s *dev, uint32_t range)
{
    (void)dev;
    (void)range;
}

static void icm_40609D_configure_sample_rate(struct lt_dev_s *dev, int sample_rate)
{
    (void)dev;
    (void)sample_rate;
}

static void icm_40609D_register_write(struct lt_dev_s *dev, uint8_t reg, uint8_t val)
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

static void icm_40609D_register_read(struct lt_dev_s *dev, uint8_t reg, uint8_t *val)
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

static void icm_40609D_multibytes_read(struct lt_dev_s *dev, uint8_t reg, uint8_t *buff, int num)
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

static uint16_t icm_40609D_FIFO_read_count(struct lt_dev_s *dev)
{
    uint8_t fifo_count_buf[2];

    icm_40609D_multibytes_read(dev, (uint8_t)ICM_BANK0_REG_DEVICE_FIFO_COUNTH, fifo_count_buf, 2);

    return (uint16_t)(((uint16_t)fifo_count_buf[0] << 8U) | (uint16_t)fifo_count_buf[1]);
}

static void icm_40609D_FIFO_reset(struct lt_dev_s *dev)
{
    uint8_t val;

    icm_40609D_register_read(dev, (uint8_t)ICM_BANK0_REG_DEVICE_SIGNAL_PATH_RESET, &val);
    val = (uint8_t)(val | 0x02U);
    icm_40609D_register_write(dev, (uint8_t)ICM_BANK0_REG_DEVICE_SIGNAL_PATH_RESET, val);
}

static int icm_40609D_FIFO_read(struct lt_dev_s *dev, struct icm_fifo_buffer_s *buffer, uint16_t samples)
{
    int i;
    volatile unsigned int transferd_size;
    volatile uint16_t valid_samples = 0U;
    int ret = 0;
    uint16_t count = samples;

    /* cppcheck-suppress misra-c2012-10.8 */
    transferd_size = (unsigned int)((unsigned int)count * (unsigned int)sizeof(struct icm_fifo_buffer_s) + 3U);

    if (transferd_size > (unsigned int)ICM_FIFO_SIZE) {
        transferd_size = (unsigned int)ICM_FIFO_SIZE;
    }

    if ((buffer->int_status & (uint8_t)ICM_INT_STATUS_BIT_FIFO_FULL_INT) != 0U) {
        icm_40609D_FIFO_reset(dev);
    }

    {
        uint16_t fifo_count_bytes = (uint16_t)(((uint16_t)buffer->fifo_count_h << 8U) | (uint16_t)buffer->fifo_count_l);
        uint16_t fifo_count_samples = (uint16_t)((uint16_t)fifo_count_bytes / (uint16_t)sizeof(struct icm_fifo_buffer_s));

        if (fifo_count_bytes >= (uint16_t)ICM_FIFO_SIZE) {
            icm_40609D_FIFO_reset(dev);
        }

        if ((uint32_t)count > (uint32_t)fifo_count_samples) {
            count = fifo_count_samples;
        }
    }

    for (i = 0; i < (int)count; i++) {
        if (((uint8_t)(buffer->packets[i].FIFO_Header & 0x68U)) == 0x68U) {
            valid_samples++;
        }
    }
    ret = (int)valid_samples;
    return ret;
}

static int icm_40609d_init(struct lt_dev_s *dev)
{
    int ret = -1;
    uint8_t val = 0x00U;

    icm_40609D_register_write(dev, (uint8_t)ICM_BANK0_REG_DEVICE_CONFIG, 0x01U);
    lt_msleep(20);

    icm_40609D_register_read(dev, (uint8_t)ICM_BANK0_REG_DEVICE_WHO_AM_I, &val);
    if (val == (uint8_t)ICM_40609D_WHOAMI_VALUE) {
        icm_40609D_register_write(dev, (uint8_t)ICM_BANK0_REG_DEVICE_FIFO_CONFIG, 0xC0U);

        icm_40609D_register_write(dev, (uint8_t)ICM_BANK0_REG_DEVICE_PWR_MGMT0, 0x0FU);
        icm_40609D_register_write(dev, (uint8_t)ICM_BANK0_REG_DEVICE_GYRO_CONFIG0, (uint8_t)((uint32_t)ICM_GYRO_FS_2000DPS | (uint32_t)ICM_GYRO_ODR_500HZ));
        icm_40609D_register_write(dev, (uint8_t)ICM_BANK0_REG_DEVICE_ACCEL_CONFIG0, (uint8_t)((uint32_t)ICM_ACC_FS_32G | (uint32_t)ICM_GYRO_ODR_500HZ));

        icm_40609D_register_write(dev, (uint8_t)ICM_BANK0_REG_DEVICE_FIFO_CONFIG1, 0x07U);
        ret = 0;
    }
    return ret;
}

static int icm_40609d_open(struct lt_dev_s *dev, uint16_t oflag)
{
    (void)oflag;
    icm_40609D_FIFO_reset(dev);
    return 0;
}

static int icm_40609d_read(struct lt_dev_s *dev, void *buffer, int size, int pos)
{
    int i;
    int transferd_size;
    int samples;
    int valided_samples;
    void *vbuf;
    struct imu_config_s *config;
    struct imu_report_s *report;
    struct icm_fifo_buffer_s icm_fifo;
    int16_t temp;
    int ret = 0;

    (void)pos;

    if (size < (int)sizeof(struct imu_report_s)) {
        ret = -1;
    } else {
        (void)memset(buffer, 0x00, (size_t)size);

        transferd_size = (int)icm_40609D_FIFO_read_count(dev);
        samples = transferd_size / (int)sizeof(struct icm_fifo_packet_s);

        vbuf = buffer;
        report = icm40609d_buffer_to_report(vbuf);
        config = icm40609d_priv_data_to_config(dev->priv_data);

        icm_40609D_multibytes_read(dev, (uint8_t)ICM_BANK0_REG_DEVICE_INT_STATUS, (uint8_t *)&icm_fifo, transferd_size + 3);
        valided_samples = 0;

        if ((icm_fifo.int_status & (uint8_t)ICM_INT_STATUS_BIT_FIFO_FULL_INT) != 0U) {
            icm_40609D_FIFO_reset(dev);
        }

        for (i = 0; i < samples; i++) {
            if (((uint8_t)(icm_fifo.packets[i].FIFO_Header & 0x68U)) == 0x68U) {
                valided_samples++;

                /* cppcheck-suppress misra-c2012-10.8 */
                temp = (int16_t)(((uint16_t)icm_fifo.packets[i].ACCEL_DATA_X1 << 8U) | (uint16_t)icm_fifo.packets[i].ACCEL_DATA_X0);
                /* cppcheck-suppress misra-c2012-10.8 */
                report->acc.data[0] += config->acc_scale * (float)temp;
                /* cppcheck-suppress misra-c2012-10.8 */
                temp = (int16_t)(((uint16_t)icm_fifo.packets[i].ACCEL_DATA_Y1 << 8U) | (uint16_t)icm_fifo.packets[i].ACCEL_DATA_Y0);
                /* cppcheck-suppress misra-c2012-10.8 */
                report->acc.data[1] += config->acc_scale * (float)temp;
                /* cppcheck-suppress misra-c2012-10.8 */
                temp = (int16_t)(((uint16_t)icm_fifo.packets[i].ACCEL_DATA_Z1 << 8U) | (uint16_t)icm_fifo.packets[i].ACCEL_DATA_Z0);
                /* cppcheck-suppress misra-c2012-10.8 */
                report->acc.data[2] += config->acc_scale * (float)temp;
                /* cppcheck-suppress misra-c2012-10.8 */
                temp = (int16_t)(((uint16_t)icm_fifo.packets[i].GYRO_DATA_X1 << 8U) | (uint16_t)icm_fifo.packets[i].GYRO_DATA_X0);
                /* cppcheck-suppress misra-c2012-10.8 */
                report->gyro.data[0] += config->gyro_scale * (float)temp;
                /* cppcheck-suppress misra-c2012-10.8 */
                temp = (int16_t)(((uint16_t)icm_fifo.packets[i].GYRO_DATA_Y1 << 8U) | (uint16_t)icm_fifo.packets[i].GYRO_DATA_Y0);
                /* cppcheck-suppress misra-c2012-10.8 */
                report->gyro.data[1] += config->gyro_scale * (float)temp;
                /* cppcheck-suppress misra-c2012-10.8 */
                temp = (int16_t)(((uint16_t)icm_fifo.packets[i].GYRO_DATA_Z1 << 8U) | (uint16_t)icm_fifo.packets[i].GYRO_DATA_Z0);
                /* cppcheck-suppress misra-c2012-10.8 */
                report->gyro.data[2] += config->gyro_scale * (float)temp;

                report->acc.temperature += ((float)((int8_t)(icm_fifo.packets[i].temperature)) * 0.5f) + 25.0f;
            } else {
                break;
            }
        }

        if (valided_samples > 0) {
            for (i = 0; i < 3; i++) {
                report->acc.data[i] /= (float)valided_samples;
                report->gyro.data[i] /= (float)valided_samples;
            }
            report->acc.temperature /= (float)valided_samples;
            report->gyro.temperature = report->acc.temperature;
            ret = (int)sizeof(struct imu_report_s);
        }
    }

    return ret;
}

/* cppcheck-suppress misra-c2012-8.7 */
void icm40609d_register(void)
{
    static struct lt_spi_dev_s  icm40609d_spi_dev;
    static struct imu_config_s  icm40609d_config;

    icm40609d_spi_dev.port = 1U;
    icm40609d_spi_dev.cs_id = 1U;
    icm40609d_spi_dev.cfg.mode = (uint16_t)((uint32_t)LT_SPI_MODE_3 | (uint32_t)LT_SPI_MSB);
    icm40609d_spi_dev.cfg.speed = 1000000U;
    icm40609d_spi_dev.cfg.width = 8U;

    icm40609d_spi_dev.dev.init = icm_40609d_init;
    icm40609d_spi_dev.dev.open = icm_40609d_open;
    icm40609d_spi_dev.dev.read = icm_40609d_read;

    icm40609d_config.acc_range = 32.0f;
    icm40609d_config.gyro_range = 2000.0f;
    icm40609d_config.acc_scale = (float)(icm40609d_config.acc_range * 9.8f / 32767.0f);
    icm40609d_config.gyro_scale = (float)(icm40609d_config.gyro_range / 57.3f / 32767.0f);

    icm40609d_spi_dev.dev.priv_data = &icm40609d_config;

    {
        static const char name[] = "icm40609d";
        (void)spi_device_register(&icm40609d_spi_dev, (const char *)name, O_RDONLY);
    }
}
