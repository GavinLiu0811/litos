#include "hal_i2c.h"
#include "hal_sensor.h"
#include <string.h>

/* Forward declarations */
int mpu6050_init(struct hal_dev_s *dev);
int mpu6050_open(struct hal_dev_s *dev, uint16_t oflag);
int mpu6050_close(struct hal_dev_s *dev);
int mpu6050_read(struct hal_dev_s *dev, void *buffer, int size, int pos);
int mpu6050_write(struct hal_dev_s *dev, const void *buffer, int size, int pos);
int mpu6050_ioctl(struct hal_dev_s *dev, uint8_t cmd, void *args);
int mpu6050_register(void);

/* Register addresses */
enum {
    MPU6050REG_SMPLRT_DIV    = 0x19U,
    MPU6050REG_CONFIG        = 0x1AU,
    MPU6050REG_GYRO_CONFIG   = 0x1BU,
    MPU6050REG_ACCEL_CONFIG  = 0x1CU,
    MPU6050REG_INT_PIN_CFG   = 0x37U,
    MPU6050REG_INT_ENABLE    = 0x38U,
    MPU6050REG_INT_STATUS    = 0x3AU,
    MPU6050REG_ACCEL_XOUT_H  = 0x3BU,
    MPU6050REG_ACCEL_XOUT_L  = 0x3CU,
    MPU6050REG_ACCEL_YOUT_H  = 0x3DU,
    MPU6050REG_ACCEL_YOUT_L  = 0x3EU,
    MPU6050REG_ACCEL_ZOUT_H  = 0x3FU,
    MPU6050REG_ACCEL_ZOUT_L  = 0x40U,
    MPU6050REG_TEMP_OUT_H    = 0x41U,
    MPU6050REG_TEMP_OUT_L    = 0x42U,
    MPU6050REG_GYRO_XOUT_H   = 0x43U,
    MPU6050REG_GYRO_XOUT_L   = 0x44U,
    MPU6050REG_GYRO_YOUT_H   = 0x45U,
    MPU6050REG_GYRO_YOUT_L   = 0x46U,
    MPU6050REG_GYRO_ZOUT_H   = 0x47U,
    MPU6050REG_GYRO_ZOUT_L   = 0x48U,
    MPU6050REG_PWR_MGMT_1    = 0x6BU,
    MPU6050REG_WHO_AM_I      = 0x75U,
};

/* WHO_AM_I values */
enum {
    MPU6050_WHO_AM_I_VALUE   = 0x68U,
    MPU6050A_WHO_AM_I_VALUE  = 0x98U,
};

/* DLPF configuration */
enum {
    BITS_DLPF_CFG_256HZ_NOLPF2 = 0x00U,
    BITS_DLPF_CFG_188HZ        = 0x01U,
    BITS_DLPF_CFG_98HZ         = 0x02U,
    BITS_DLPF_CFG_42HZ         = 0x03U,
    BITS_DLPF_CFG_20HZ         = 0x04U,
    BITS_DLPF_CFG_10HZ         = 0x05U,
    BITS_DLPF_CFG_5HZ          = 0x06U,
    BITS_DLPF_CFG_2100HZ_NOLPF = 0x07U,
    BITS_DLPF_CFG_MASK         = 0x07U,
    MODE_CHANGE_DELAY_MS       = 50U,
};

static void mpu6050_delay_us(uint32_t us)
{
    volatile int32_t i;
    volatile int32_t j;

    for (i = (int32_t)us; i > 0; i--) {
        for (j = 20; j > 0; j--) {
        }
    }
}

struct mpu6050_config_s {
    float acc_range;
    float gyro_range;
    float acc_scale;
    float gyro_scale;
};

int mpu6050_init(struct hal_dev_s *dev)
{
    uint8_t result;
    int ret;

    ret = (int)hal_i2c_read_from_addr(dev, (uint8_t)MPU6050REG_WHO_AM_I, &result, 1);
    if (ret >= 0) {
        if (result == (uint8_t)MPU6050_WHO_AM_I_VALUE) {
            (void)printf("mpu6050 found\n");
            ret = 0;
        } else if (result == (uint8_t)MPU6050A_WHO_AM_I_VALUE) {
            (void)printf("mpu6050a found\n");
            ret = 0;
        } else {
            (void)printf("init mpu6050 failed\n");
            ret = -1;
        }
    } else {
        ret = -1;
    }
    return ret;
}

static int mpu6050_init_device(struct hal_dev_s *dev)
{
    uint8_t reg_val;
    int8_t result;
    int ret;

    ret = 0;
    reg_val = 0x80U;
    result = (int8_t)hal_i2c_write_to_addr(dev, (uint8_t)MPU6050REG_PWR_MGMT_1, &reg_val, 1);
    if (result < 0) {
        (void)printf("[%s] set MPU6050REG_PWR_MGMT_1 failed\r\n", __func__);
        ret = -1;
    } else {
        mpu6050_delay_us(50000U);
        reg_val = 0x03U;
        result = (int8_t)hal_i2c_write_to_addr(dev, (uint8_t)MPU6050REG_PWR_MGMT_1, &reg_val, 1);
        if (result >= 0) {
            reg_val = 0x01U;
            result = (int8_t)hal_i2c_write_to_addr(dev, (uint8_t)MPU6050REG_SMPLRT_DIV, &reg_val, 1);
            if (result >= 0) {
                reg_val = (uint8_t)BITS_DLPF_CFG_42HZ;
                result = (int8_t)hal_i2c_write_to_addr(dev, (uint8_t)MPU6050REG_CONFIG, &reg_val, 1);
                if (result >= 0) {
                    reg_val = 0x18U;
                    result = (int8_t)hal_i2c_write_to_addr(dev, (uint8_t)MPU6050REG_GYRO_CONFIG, &reg_val, 1);
                    if (result >= 0) {
                        reg_val = 0x10U;
                        result = (int8_t)hal_i2c_write_to_addr(dev, (uint8_t)MPU6050REG_ACCEL_CONFIG, &reg_val, 1);
                        if (result < 0) {
                            (void)printf("[%s] set MPU6050REG_ACCEL_CONFIG failed\r\n", __func__);
                            ret = -1;
                        }
                    } else {
                        (void)printf("[%s] set MPU6050REG_GYRO_CONFIG failed\r\n", __func__);
                        ret = -1;
                    }
                } else {
                    (void)printf("[%s] set MPU6050REG_CONFIG failed\r\n", __func__);
                    ret = -1;
                }
            } else {
                (void)printf("[%s] set MPU6050REG_SMPLRT_DIV failed\r\n", __func__);
                ret = -1;
            }
        } else {
            (void)printf("[%s] set MPU6050REG_PWR_MGMT_1 failed\r\n", __func__);
            ret = -1;
        }
    }
    return ret;
}

int mpu6050_open(struct hal_dev_s *dev, uint16_t oflag)
{
    (void)oflag;
    return mpu6050_init_device(dev);
}

int mpu6050_close(struct hal_dev_s *dev)
{
    (void)dev;
    (void)printf("close mpu6050 ok\n");
    return 0;
}

int mpu6050_read(struct hal_dev_s *dev, void *buffer, int size, int pos)
{
    int32_t i;
    int ret;
    uint8_t buff[14];
    int16_t acc[3];
    int16_t temp;
    int16_t gyro[3];
    struct imu_report_s *imu;
    struct mpu6050_config_s *config;
    int32_t read_num;

    (void)pos;

    (void)memcpy(&imu, &buffer, sizeof(imu));
    (void)memcpy(&config, &dev->priv_data, sizeof(config));

    ret = 0;
    read_num = (int32_t)(size / (int)sizeof(struct imu_report_s));

    for (i = 0; i < read_num; i++) {
        ret += (int)hal_i2c_read_from_addr(dev, (uint8_t)MPU6050REG_ACCEL_XOUT_H, buff, 14);
        acc[0] = (int16_t)(uint32_t)(((uint32_t)buff[0] << 8U) | (uint32_t)buff[1]);
        acc[1] = (int16_t)(uint32_t)(((uint32_t)buff[2] << 8U) | (uint32_t)buff[3]);
        acc[2] = (int16_t)(uint32_t)(((uint32_t)buff[4] << 8U) | (uint32_t)buff[5]);
        temp = (int16_t)(uint32_t)(((uint32_t)buff[6] << 8U) | (uint32_t)buff[7]);
        gyro[0] = (int16_t)(uint32_t)(((uint32_t)buff[8] << 8U) | (uint32_t)buff[9]);
        gyro[1] = (int16_t)(uint32_t)(((uint32_t)buff[10] << 8U) | (uint32_t)buff[11]);
        gyro[2] = (int16_t)(uint32_t)(((uint32_t)buff[12] << 8U) | (uint32_t)buff[13]);

        imu->acc.data[0] = (float)acc[0] * config->acc_scale;
        imu->acc.data[1] = (float)acc[1] * config->acc_scale;
        imu->acc.data[2] = (float)acc[2] * config->acc_scale;

        imu->gyro.data[0] = (float)gyro[0] * config->gyro_scale;
        imu->gyro.data[1] = (float)gyro[1] * config->gyro_scale;
        imu->gyro.data[2] = (float)gyro[2] * config->gyro_scale;

        imu->acc.temperature = 36.53f + (float)temp / 340.0f;
        imu->gyro.temperature = imu->acc.temperature;

        imu++;
    }
    return ret;
}

int mpu6050_write(struct hal_dev_s *dev, const void *buffer, int size, int pos)
{
    (void)dev;
    (void)buffer;
    (void)pos;
    (void)printf("write mpu6050: %d\n", size);
    return size;
}

int mpu6050_ioctl(struct hal_dev_s *dev, uint8_t cmd, void *args)
{
    (void)dev;
    (void)cmd;
    (void)args;
    (void)printf("ioctl mpu6050 OK\n");
    return 0;
}

/* cppcheck-suppress misra-c2012-8.7 */
int mpu6050_register(void)
{
    static struct hal_i2c_dev_s ldev;
    static struct mpu6050_config_s lcfg;

    ldev.port      = 0U;
    ldev.address   = 0x69U;
    ldev.cfg.flags = (uint8_t)(HAL_I2C_WR | HAL_I2C_RD);
    ldev.cfg.speed = 1200000U;
    ldev.cfg.width = 8U;

    ldev.dev.init  = mpu6050_init;
    ldev.dev.open  = mpu6050_open;
    ldev.dev.close = mpu6050_close;
    ldev.dev.read  = mpu6050_read;
    ldev.dev.write = mpu6050_write;
    ldev.dev.ioctl = mpu6050_ioctl;

    lcfg.acc_range = 8.0f;
    lcfg.gyro_range = 2000.0f;
    lcfg.acc_scale = 0.002387768f;
    lcfg.gyro_scale = 0.001065185f;
    ldev.dev.priv_data = &lcfg;

    (void)hal_i2c_device_register(&ldev, "mpu6050-0", HAL_O_RDWR | HAL_DEV_STANDALONE);
    return 0;
}
