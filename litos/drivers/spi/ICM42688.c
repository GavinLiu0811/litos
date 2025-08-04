// ICM-42688 driver adapted from ICM-40609D base
#include "spi.h"
#include "device_types.h"
#include "litos.h"
#include "string.h"

#define ICM_42688_WHOAMI_VALUE                   0x47

#define ICM_BANK0_REG_DEVICE_CONFIG              0x11
#define ICM_BANK0_REG_PWR_MGMT0                  0x4E
#define ICM_BANK0_REG_GYRO_CONFIG0               0x4F
#define ICM_BANK0_REG_ACCEL_CONFIG0              0x50
#define ICM_BANK0_REG_DEVICE_FIFO_CONFIG         0x16
#define ICM_BANK0_REG_DEVICE_FIFO_CONFIG1        0x5F
#define ICM_BANK0_REG_DEVICE_FIFO_COUNTH         0x2E
#define ICM_BANK0_REG_DEVICE_FIFO_COUNTL         0x2F
#define ICM_BANK0_REG_DEVICE_FIFO_DATA           0x30
#define ICM_BANK0_REG_DEVICE_WHO_AM_I            0x75
#define ICM_BANK0_REG_DEVICE_SIGNAL_PATH_RESET   0x4B
#define ICM_BANK0_REG_DEVICE_INT_STATUS          0x2D

#define ICM_INT_STATUS_BIT_FIFO_FULL_INT         0x02

#define ICM_FIFO_SIZE                            2048

struct imu_config_s{
	float acc_range;
	float gyro_range;
	float acc_scale;
	float gyro_scale;
};

struct __attribute__((packed)) icm_fifo_packet_s  {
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

struct __attribute__((packed)) icm_fifo_buffer_s{
    struct icm_fifo_packet_s packets[ICM_FIFO_SIZE / sizeof(struct icm_fifo_packet_s)];
};

struct icm_fifo_buffer_s icm_fifo_data;

static void icm_42688_register_write(struct lt_dev_s *dev,uint8_t reg,uint8_t val);
static void icm_42688_register_read(struct lt_dev_s *dev,uint8_t reg,uint8_t *val);
static void icm_42688_multibytes_read(struct lt_dev_s *dev,uint8_t reg, uint8_t *buff, int32_t num);

static void icm_42688_register_write(struct lt_dev_s *dev,uint8_t reg,uint8_t val)
{
	struct lt_spi_msg_s msg;
    uint8_t send_buffer[2];
    uint8_t recv_buffer[2];

	msg.recv_buffer = recv_buffer;
	msg.send_buffer = send_buffer;
	msg.length      = 2;
	msg.cs_release  = 1;
	msg.cs_take     = 1;

    send_buffer[0] = reg;
    send_buffer[1] = val;

	spi_transfer(dev,&msg);
}

static void icm_42688_register_read(struct lt_dev_s *dev,uint8_t reg,uint8_t *val)
{
	struct lt_spi_msg_s msg;
    uint8_t send_buffer[2];
    uint8_t recv_buffer[2];

	msg.recv_buffer = recv_buffer;
	msg.send_buffer = send_buffer;
	msg.length      = 2;
	msg.cs_release  = 1;
	msg.cs_take     = 1;

    send_buffer[0] = (0x80 | reg);
    send_buffer[1] = 0x00;
	spi_transfer(dev,&msg);

    *val = recv_buffer[1];
}

static void icm_42688_multibytes_read(struct lt_dev_s *dev,uint8_t reg, uint8_t *buff, int32_t num)
{
	uint8_t cmd = (0x80 | reg);
	struct lt_spi_msg_s msg;

	msg.recv_buffer = NULL;
	msg.send_buffer = &cmd;
	msg.length      = 1;
	msg.cs_take     = 1;
	msg.cs_release  = 0;
	spi_transfer(dev, &msg);

	msg.recv_buffer = buff;
	msg.send_buffer = NULL;
	msg.length      = num;
	msg.cs_take     = 0;
	msg.cs_release  = 1;
	spi_transfer(dev, &msg);
}

int32_t icm_42688_init(struct lt_dev_s *dev)
{
	uint8_t val = 0;
	icm_42688_register_write(dev, ICM_BANK0_REG_DEVICE_CONFIG, 0x01);
	lt_msleep(20);
	icm_42688_register_read(dev, ICM_BANK0_REG_DEVICE_WHO_AM_I, &val);
	if (val != ICM_42688_WHOAMI_VALUE)
		return -1;

	icm_42688_register_write(dev, ICM_BANK0_REG_PWR_MGMT0, 0x0F); //Enable Gyroscope and Accelerometer
	icm_42688_register_write(dev, ICM_BANK0_REG_GYRO_CONFIG0, 0x06); // Gyro ODR to 1KHz
	icm_42688_register_write(dev, ICM_BANK0_REG_ACCEL_CONFIG0, 0x06); // ACC ODR to 1KHz
	icm_42688_register_write(dev, ICM_BANK0_REG_DEVICE_FIFO_CONFIG, 0x40); // Stream-to-FIFO Mode
	icm_42688_register_write(dev, ICM_BANK0_REG_DEVICE_FIFO_CONFIG1, 0x07);// Enable All sensors to FIFO

	return 0;
}

int32_t icm_42688_open(struct lt_dev_s *dev, uint16_t oflag)
{
	uint8_t val;
	icm_42688_register_read(dev, ICM_BANK0_REG_DEVICE_SIGNAL_PATH_RESET, &val);
	val |= 0x02;
	icm_42688_register_write(dev, ICM_BANK0_REG_DEVICE_SIGNAL_PATH_RESET, val);
	return 0;
}

int32_t icm_42688_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos)
{
	int32_t i;
	int32_t valided_samples = 0;
	int32_t samples;
	struct imu_config_s *config = (struct imu_config_s *)dev->priv_data;
	struct imu_report_s *report = (struct imu_report_s *)buffer;
	
	int16_t temp;

	if (size < sizeof(struct imu_report_s)) return -1;
	memset(buffer, 0x00, size);

	uint8_t fifo_count_buf[2];
	icm_42688_multibytes_read(dev, ICM_BANK0_REG_DEVICE_FIFO_COUNTH, fifo_count_buf, 2);
	int32_t fifo_bytes = (fifo_count_buf[0] << 8 | fifo_count_buf[1]);
	samples = fifo_bytes / sizeof(struct icm_fifo_packet_s);

	icm_42688_multibytes_read(dev, ICM_BANK0_REG_DEVICE_FIFO_DATA, (uint8_t *)&icm_fifo_data, fifo_bytes);

	for (i = 0; i < samples; i++) {
		if ((icm_fifo_data.packets[i].FIFO_Header & 0x80) == 0) {
			valided_samples++;
			temp = (icm_fifo_data.packets[i].ACCEL_DATA_X1 << 8) | icm_fifo_data.packets[i].ACCEL_DATA_X0;
			report->acc.data[0] += config->acc_scale * (float)(temp);
			temp = (icm_fifo_data.packets[i].ACCEL_DATA_Y1 << 8) | icm_fifo_data.packets[i].ACCEL_DATA_Y0;
			report->acc.data[1] += config->acc_scale * (float)(temp);
			temp = (icm_fifo_data.packets[i].ACCEL_DATA_Z1 << 8) | icm_fifo_data.packets[i].ACCEL_DATA_Z0;
			report->acc.data[2] += config->acc_scale * (float)(temp);
			temp = (icm_fifo_data.packets[i].GYRO_DATA_X1 << 8) | icm_fifo_data.packets[i].GYRO_DATA_X0;
			report->gyro.data[0] += config->gyro_scale * (float)(temp);
			temp = (icm_fifo_data.packets[i].GYRO_DATA_Y1 << 8) | icm_fifo_data.packets[i].GYRO_DATA_Y0;
			report->gyro.data[1] += config->gyro_scale * (float)(temp);
			temp = (icm_fifo_data.packets[i].GYRO_DATA_Z1 << 8) | icm_fifo_data.packets[i].GYRO_DATA_Z0;
			report->gyro.data[2] += config->gyro_scale * (float)(temp);
			report->acc.temperature += (float)((int8_t)(icm_fifo_data.packets[i].temperature)) * 0.5f + 25.f;
		}
	}

	if (valided_samples > 0) {
		for (i = 0; i < 3; i++) {
			report->acc.data[i] /= valided_samples;
			report->gyro.data[i] /= valided_samples;
		}
		report->acc.temperature /= valided_samples;
		report->gyro.temperature = report->acc.temperature;
		return sizeof(struct imu_report_s);
	}
	return 0;
}

struct lt_spi_dev_s icm42688_spi_dev;
struct imu_config_s icm42688_config;

void icm42688_register(void)
{
	icm42688_spi_dev.port      = 1;
	icm42688_spi_dev.cs_id     = 1;
	icm42688_spi_dev.cfg.mode  = LT_SPI_MODE_3 | LT_SPI_MSB;
	icm42688_spi_dev.cfg.speed = 8000000; // 8Mbps
	icm42688_spi_dev.cfg.width = 8;

	icm42688_spi_dev.dev.init  = icm_42688_init;
	icm42688_spi_dev.dev.open  = icm_42688_open;
	icm42688_spi_dev.dev.read  = icm_42688_read;

	icm42688_config.acc_range  = 16.0f;
	icm42688_config.gyro_range = 2000.0f;
	icm42688_config.acc_scale  = icm42688_config.acc_range * 9.8f / 32767.0f;
	icm42688_config.gyro_scale = icm42688_config.gyro_range / 57.3f / 32767.0f;

	icm42688_spi_dev.dev.priv_data = &icm42688_config;
	spi_device_register(&icm42688_spi_dev,"icm42688",O_RDONLY);
}
