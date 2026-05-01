#include "spi.h"
#include "device_types.h"
#include "litos.h"
#include "string.h"
#include "lsh.h"

/* WHOAMI */
enum {
    ICM_40607_WHOAMI_VALUE = 0x38U,
    ICM_42688_WHOAMI_VALUE = 71U
};

/* Temperature */
static const float TEMPERATURE_SENSITIVITY = 132.48f;
static const float TEMPERATURE_OFFSET = 25.0f;

/* Register addresses */
enum {
    ICM_BANK0_REG_DEVICE_CONFIG       = 0x11U,
    ICM_BANK0_REG_INT_CONFIG          = 0x14U,
    ICM_BANK0_REG_FIFO_CONFIG         = 0x16U,
    ICM_BANK0_REG_TEMP_DATA1          = 0x1DU,
    ICM_BANK0_REG_TEMP_DATA0          = 0x1EU,
    ICM_BANK0_REG_ACCEL_DATA_X1       = 0x1FU,
    ICM_BANK0_REG_ACCEL_DATA_X0       = 0x20U,
    ICM_BANK0_REG_ACCEL_DATA_Y1       = 0x21U,
    ICM_BANK0_REG_ACCEL_DATA_Y0       = 0x22U,
    ICM_BANK0_REG_ACCEL_DATA_Z1       = 0x23U,
    ICM_BANK0_REG_ACCEL_DATA_Z0       = 0x24U,
    ICM_BANK0_REG_GYRO_DATA_X1        = 0x25U,
    ICM_BANK0_REG_GYRO_DATA_X0        = 0x26U,
    ICM_BANK0_REG_GYRO_DATA_Y1        = 0x27U,
    ICM_BANK0_REG_GYRO_DATA_Y0        = 0x28U,
    ICM_BANK0_REG_GYRO_DATA_Z1        = 0x29U,
    ICM_BANK0_REG_GYRO_DATA_Z0        = 0x2AU,
    ICM_BANK0_REG_INT_STATUS          = 0x2DU,
    ICM_BANK0_REG_FIFO_COUNTH         = 0x2EU,
    ICM_BANK0_REG_FIFO_COUNTL         = 0x2FU,
    ICM_BANK0_REG_FIFO_DATA           = 0x30U,
    ICM_BANK0_REG_APEX_DATA0          = 0x31U,
    ICM_BANK0_REG_APEX_DATA1          = 0x32U,
    ICM_BANK0_REG_APEX_DATA2          = 0x33U,
    ICM_BANK0_REG_APEX_DATA3          = 0x34U,
    ICM_BANK0_REG_APEX_DATA4          = 0x35U,
    ICM_BANK0_REG_APEX_DATA5          = 0x36U,
    ICM_BANK0_REG_INT_STATUS2         = 0x37U,
    ICM_BANK0_REG_INT_STATUS3         = 0x38U,
    ICM_BANK0_REG_SIGNAL_PATH_RESET   = 0x4BU,
    ICM_BANK0_REG_INTF_CONFIG0        = 0x4CU,
    ICM_BANK0_REG_PWR_MGMT0           = 0x4EU,
    ICM_BANK0_REG_GYRO_CONFIG0        = 0x4FU,
    ICM_BANK0_REG_ACCEL_CONFIG0       = 0x50U,
    ICM_BANK0_REG_GYRO_CONFIG1        = 0x51U,
    ICM_BANK0_REG_GYRO_ACCEL_CONFIG0  = 0x52U,
    ICM_BANK0_REG_ACCEL_CONFIG1       = 0x53U,
    ICM_BANK0_REG_TMST_CONFIG         = 0x54U,
    ICM_BANK0_REG_APEX_CONFIG0        = 0x56U,
    ICM_BANK0_REG_SMD_CONFIG          = 0x57U,
    ICM_BANK0_REG_FIFO_CONFIG1        = 0x5FU,
    ICM_BANK0_REG_FIFO_CONFIG2        = 0x60U,
    ICM_BANK0_REG_FIFO_CONFIG3        = 0x61U,
    ICM_BANK0_REG_INT_CONFIG0         = 0x63U,
    ICM_BANK0_REG_INT_SOURCE0         = 0x65U,
    ICM_BANK0_REG_WHO_AM_I            = 0x75U,
    ICM_BANK0_REG_REG_BANK_SEL        = 0x76U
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
    ICM40607_ACC_FS_16G   = 0x00U,
    ICM40607_ACC_FS_8G    = 0x20U,
    ICM40607_ACC_FS_4G    = 0x40U,
    ICM40607_ACC_FS_2G    = 0x60U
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
static void icm40607_register_write(struct lt_dev_s *dev, uint8_t reg, uint8_t val);
static void icm40607_register_read(struct lt_dev_s *dev, uint8_t reg, uint8_t *val);
static void icm40607_multibytes_read(struct lt_dev_s *dev, uint8_t reg, uint8_t *buff, int32_t num);
static uint16_t icm40607_FIFO_read_count(struct lt_dev_s *dev);
static void icm40607_FIFO_reset(struct lt_dev_s *dev);
static int32_t icm40607_FIFO_read(struct lt_dev_s *dev, struct icm_fifo_buffer_s *buffer, uint16_t samples);
static int32_t icm40607_init(struct lt_dev_s *dev);
static int32_t icm40607_open(struct lt_dev_s *dev, uint16_t oflag);
static int32_t icm40607_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos);

/* External function prototypes */
void icm40607_register(void);

static struct imu_report_s *icm40607_buffer_to_report(void *buffer)
{
    struct imu_report_s *report;
    (void)memcpy(&report, &buffer, sizeof(report));
    return report;
}

static struct imu_config_s *icm40607_priv_data_to_config(void *priv_data)
{
    struct imu_config_s *config;
    (void)memcpy(&config, &priv_data, sizeof(config));
    return config;
}

static void icm40607_configure_accel(struct lt_dev_s *dev, uint32_t range)
{
    (void)dev;
    (void)range;
}

static void icm40607_configure_gyro(struct lt_dev_s *dev, uint32_t range)
{
    (void)dev;
    (void)range;
}

static void icm40607_configure_sample_rate(struct lt_dev_s *dev, int32_t sample_rate)
{
    (void)dev;
    (void)sample_rate;
}

static void icm40607_register_write(struct lt_dev_s *dev, uint8_t reg, uint8_t val)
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

static void icm40607_register_read(struct lt_dev_s *dev, uint8_t reg, uint8_t *val)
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

static int16_t icm40607_bytes_to_int16(uint8_t hi, uint8_t lo)
{
    uint16_t u_val;
    const uint8_t src[2] = {lo, hi};
    (void)memcpy((void *)&u_val, (const void *)src, sizeof(u_val));
    return (int16_t)u_val;
}

static void icm40607_multibytes_read(struct lt_dev_s *dev, uint8_t reg, uint8_t *buff, int32_t num)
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

static uint16_t icm40607_FIFO_read_count(struct lt_dev_s *dev)
{
    uint8_t fifo_count_buf[2];

    icm40607_multibytes_read(dev, (uint8_t)ICM_BANK0_REG_FIFO_COUNTH, fifo_count_buf, 2);

    return (uint16_t)(((uint16_t)fifo_count_buf[0] << 8U) | (uint16_t)fifo_count_buf[1]);
}

static void icm40607_FIFO_reset(struct lt_dev_s *dev)
{
    uint8_t val;

    icm40607_register_read(dev, (uint8_t)ICM_BANK0_REG_SIGNAL_PATH_RESET, &val);
    val = (uint8_t)(val | 0x02U);
    icm40607_register_write(dev, (uint8_t)ICM_BANK0_REG_SIGNAL_PATH_RESET, val);
}

static int32_t icm40607_FIFO_read(struct lt_dev_s *dev, struct icm_fifo_buffer_s *buffer, uint16_t samples)
{
    int32_t i;
    volatile int32_t transferd_size;
    volatile uint16_t valid_samples = 0U;
    int32_t ret = 0;
    uint16_t count = samples;

    {
        uint32_t u32_size = (uint32_t)count * (uint32_t)sizeof(struct icm_fifo_buffer_s);
        u32_size += 3U;
        transferd_size = (int32_t)u32_size;
    }

    if ((uint32_t)transferd_size > (uint32_t)ICM_FIFO_SIZE) {
        transferd_size = (int32_t)(uint32_t)ICM_FIFO_SIZE;
    }

    if ((buffer->int_status & (uint8_t)ICM_INT_STATUS_BIT_FIFO_FULL_INT) != 0U) {
        icm40607_FIFO_reset(dev);
    }

    {
        uint16_t fifo_count_bytes = (uint16_t)(((uint16_t)buffer->fifo_count_h << 8U) | (uint16_t)buffer->fifo_count_l);
        uint16_t fifo_count_samples = (uint16_t)((uint16_t)fifo_count_bytes / (uint16_t)sizeof(struct icm_fifo_buffer_s));

        if (fifo_count_bytes >= (uint16_t)ICM_FIFO_SIZE) {
            icm40607_FIFO_reset(dev);
        }

        if ((uint32_t)count > (uint32_t)fifo_count_samples) {
            count = fifo_count_samples;
        }
    }

    for (i = 0; i < (int32_t)count; i++) {
        if (((uint8_t)(buffer->packets[i].FIFO_Header & 0x68U)) == 0x68U) {
            valid_samples++;
        }
    }
    ret = (int32_t)valid_samples;
    return ret;
}

static int32_t icm40607_init(struct lt_dev_s *dev)
{
    int32_t ret = 0;
    uint8_t val = 0x00U;

    icm40607_register_write(dev, (uint8_t)ICM_BANK0_REG_DEVICE_CONFIG, 0x01U);
    lt_msleep(20);

    icm40607_register_read(dev, (uint8_t)ICM_BANK0_REG_WHO_AM_I, &val);

    if (val == (uint8_t)ICM_40607_WHOAMI_VALUE) {
        lsh_printf("[DRV]ICM40607\r\n");
    } else if (val == (uint8_t)ICM_42688_WHOAMI_VALUE) {
        lsh_printf("[DRV]ICM42688\r\n");
    } else {
        lsh_printf("[DRV]id error:0x%02x\r\n", val);
        ret = -1;
    }

    if (ret == 0) {
        icm40607_register_write(dev, (uint8_t)ICM_BANK0_REG_FIFO_CONFIG, 0xC0U);

        icm40607_register_write(dev, (uint8_t)ICM_BANK0_REG_PWR_MGMT0, 0x0FU);
        icm40607_register_write(dev, (uint8_t)ICM_BANK0_REG_GYRO_CONFIG0, (uint8_t)((uint32_t)ICM_GYRO_FS_2000DPS | (uint32_t)ICM_GYRO_ODR_2KHZ));
        icm40607_register_write(dev, (uint8_t)ICM_BANK0_REG_ACCEL_CONFIG0, (uint8_t)((uint32_t)ICM40607_ACC_FS_16G | (uint32_t)ICM_ACC_ODR_2KHZ));

        icm40607_register_write(dev, (uint8_t)ICM_BANK0_REG_FIFO_CONFIG1, 0x07U);
    }

    return ret;
}

static int32_t icm40607_open(struct lt_dev_s *dev, uint16_t oflag)
{
    (void)oflag;
    icm40607_FIFO_reset(dev);
    return 0;
}

static int32_t icm40607_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos)
{
    int32_t i;
    int32_t transferd_size;
    int32_t samples;
    int32_t valided_samples;
    void *vbuf;
    struct imu_config_s *config;
    struct imu_report_s *report;
    struct icm_fifo_buffer_s icm_fifo;
    int16_t temp;
    int32_t ret = 0;

    (void)pos;

    if (size < (int32_t)sizeof(struct imu_report_s)) {
        ret = -1;
    } else {
        (void)memset(buffer, 0x00, (size_t)size);

        transferd_size = (int32_t)icm40607_FIFO_read_count(dev);
        samples = transferd_size / (int32_t)sizeof(struct icm_fifo_packet_s);

        vbuf = buffer;
        report = icm40607_buffer_to_report(vbuf);
        config = icm40607_priv_data_to_config(dev->priv_data);

        icm40607_multibytes_read(dev, (uint8_t)ICM_BANK0_REG_INT_STATUS, (uint8_t *)&icm_fifo, transferd_size + 3);
        valided_samples = 0;

        if ((icm_fifo.int_status & (uint8_t)ICM_INT_STATUS_BIT_FIFO_FULL_INT) != 0U) {
            icm40607_FIFO_reset(dev);
        }

        for (i = 0; i < samples; i++) {
            if (((uint8_t)(icm_fifo.packets[i].FIFO_Header & 0x68U)) == 0x68U) {
                valided_samples++;

                temp = icm40607_bytes_to_int16(icm_fifo.packets[i].ACCEL_DATA_X1, icm_fifo.packets[i].ACCEL_DATA_X0);
                report->acc.data[0] += config->acc_scale * (float)temp;
                temp = icm40607_bytes_to_int16(icm_fifo.packets[i].ACCEL_DATA_Y1, icm_fifo.packets[i].ACCEL_DATA_Y0);
                report->acc.data[1] += config->acc_scale * (float)temp;
                temp = icm40607_bytes_to_int16(icm_fifo.packets[i].ACCEL_DATA_Z1, icm_fifo.packets[i].ACCEL_DATA_Z0);
                report->acc.data[2] += config->acc_scale * (float)temp;
                temp = icm40607_bytes_to_int16(icm_fifo.packets[i].GYRO_DATA_X1, icm_fifo.packets[i].GYRO_DATA_X0);
                report->gyro.data[0] += config->gyro_scale * (float)temp;
                temp = icm40607_bytes_to_int16(icm_fifo.packets[i].GYRO_DATA_Y1, icm_fifo.packets[i].GYRO_DATA_Y0);
                report->gyro.data[1] += config->gyro_scale * (float)temp;
                temp = icm40607_bytes_to_int16(icm_fifo.packets[i].GYRO_DATA_Z1, icm_fifo.packets[i].GYRO_DATA_Z0);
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
            ret = (int32_t)sizeof(struct imu_report_s);
        }
    }

    return ret;
}

void icm40607_register(void)
{
    static struct lt_spi_dev_s  icm40607_spi_dev;
    static struct imu_config_s  icm40607_config;

    icm40607_spi_dev.port = 1U;
    icm40607_spi_dev.cs_id = 1U;
    icm40607_spi_dev.cfg.mode = (uint16_t)((uint32_t)LT_SPI_MODE_3 | (uint32_t)LT_SPI_MSB);
    icm40607_spi_dev.cfg.speed = 20000000U;
    icm40607_spi_dev.cfg.width = 8U;

    icm40607_spi_dev.dev.init = icm40607_init;
    icm40607_spi_dev.dev.open = icm40607_open;
    icm40607_spi_dev.dev.read = icm40607_read;

    icm40607_config.acc_range = 16.0f;
    icm40607_config.gyro_range = 2000.0f;
    icm40607_config.acc_scale = icm40607_config.acc_range * 9.8f / 32767.0f;
    icm40607_config.gyro_scale = icm40607_config.gyro_range / 57.3f / 32767.0f;

    icm40607_spi_dev.dev.priv_data = &icm40607_config;

    {
        static const char name[] = "icm40607";
        (void)spi_device_register(&icm40607_spi_dev, (const char *)name, O_RDONLY);
    }
}
