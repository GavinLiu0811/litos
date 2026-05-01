/**
 * @file    mpu6050.c
 * @brief   MPU6050 六轴 IMU（加速度计+陀螺仪）I2C 驱动
 * @author  litos Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - v1.0: 初始版本
 *
 * @details MPU6050 是 InvenSense 出品的 6 轴运动跟踪传感器，
 *          集成三轴加速度计和三轴陀螺仪，支持 I2C 接口。
 *          本驱动提供设备配置、加速度/陀螺仪/温度数据读取。
 */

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

/**
 * @name Register Addresses
 * @brief MPU6050 寄存器地址
 * @{
 */
enum {
    MPU6050REG_SMPLRT_DIV    = 0x19U, /**< 采样率分频寄存器 */
    MPU6050REG_CONFIG        = 0x1AU, /**< 配置寄存器 */
    MPU6050REG_GYRO_CONFIG   = 0x1BU, /**< 陀螺仪配置寄存器 */
    MPU6050REG_ACCEL_CONFIG  = 0x1CU, /**< 加速度计配置寄存器 */
    MPU6050REG_INT_PIN_CFG   = 0x37U, /**< 中断引脚配置 */
    MPU6050REG_INT_ENABLE    = 0x38U, /**< 中断使能 */
    MPU6050REG_INT_STATUS    = 0x3AU, /**< 中断状态 */
    MPU6050REG_ACCEL_XOUT_H  = 0x3BU, /**< 加速度 X 高字节 */
    MPU6050REG_ACCEL_XOUT_L  = 0x3CU, /**< 加速度 X 低字节 */
    MPU6050REG_ACCEL_YOUT_H  = 0x3DU, /**< 加速度 Y 高字节 */
    MPU6050REG_ACCEL_YOUT_L  = 0x3EU, /**< 加速度 Y 低字节 */
    MPU6050REG_ACCEL_ZOUT_H  = 0x3FU, /**< 加速度 Z 高字节 */
    MPU6050REG_ACCEL_ZOUT_L  = 0x40U, /**< 加速度 Z 低字节 */
    MPU6050REG_TEMP_OUT_H    = 0x41U, /**< 温度高字节 */
    MPU6050REG_TEMP_OUT_L    = 0x42U, /**< 温度低字节 */
    MPU6050REG_GYRO_XOUT_H   = 0x43U, /**< 陀螺仪 X 高字节 */
    MPU6050REG_GYRO_XOUT_L   = 0x44U, /**< 陀螺仪 X 低字节 */
    MPU6050REG_GYRO_YOUT_H   = 0x45U, /**< 陀螺仪 Y 高字节 */
    MPU6050REG_GYRO_YOUT_L   = 0x46U, /**< 陀螺仪 Y 低字节 */
    MPU6050REG_GYRO_ZOUT_H   = 0x47U, /**< 陀螺仪 Z 高字节 */
    MPU6050REG_GYRO_ZOUT_L   = 0x48U, /**< 陀螺仪 Z 低字节 */
    MPU6050REG_PWR_MGMT_1    = 0x6BU, /**< 电源管理寄存器 1 */
    MPU6050REG_WHO_AM_I      = 0x75U, /**< WHO_AM_I 寄存器 */
};
/** @} */

/** @name WHO_AM_I Values */
/** @{ */
enum {
    MPU6050_WHO_AM_I_VALUE   = 0x68U, /**< MPU6050 ID 值 */
    MPU6050A_WHO_AM_I_VALUE  = 0x98U, /**< MPU6050A ID 值 */
};
/** @} */

/** @name DLPF Configuration */
/** @{ */
enum {
    BITS_DLPF_CFG_256HZ_NOLPF2 = 0x00U, /**< 256Hz, 无 LPF2 */
    BITS_DLPF_CFG_188HZ        = 0x01U, /**< 188Hz LPF */
    BITS_DLPF_CFG_98HZ         = 0x02U, /**< 98Hz LPF */
    BITS_DLPF_CFG_42HZ         = 0x03U, /**< 42Hz LPF */
    BITS_DLPF_CFG_20HZ         = 0x04U, /**< 20Hz LPF */
    BITS_DLPF_CFG_10HZ         = 0x05U, /**< 10Hz LPF */
    BITS_DLPF_CFG_5HZ          = 0x06U, /**< 5Hz LPF */
    BITS_DLPF_CFG_2100HZ_NOLPF = 0x07U, /**< 2100Hz, 无 LPF */
    BITS_DLPF_CFG_MASK         = 0x07U, /**< DLPF 配置掩码 */
    MODE_CHANGE_DELAY_MS       = 50U,   /**< 模式切换延时 (ms) */
};
/** @} */

/**
 * @brief  微秒级忙等待延时
 * @param[in] us 延时的微秒数
 */
static void mpu6050_delay_us(uint32_t us)
{
    volatile int32_t i;
    volatile int32_t j;

    for (i = (int32_t)us; i > 0; i--) {
        for (j = 20; j > 0; j--) {
        }
    }
}

/**
 * @struct  mpu6050_config_s
 * @brief   MPU6050 配置参数结构体
 */
struct mpu6050_config_s {
    float acc_range;   /**< 加速度计量程 (g) */
    float gyro_range;  /**< 陀螺仪量程 (deg/s) */
    float acc_scale;   /**< 加速度计缩放系数 */
    float gyro_scale;  /**< 陀螺仪缩放系数 */
};

/**
 * @brief  初始化 MPU6050：读取 WHO_AM_I 确认设备类型
 * @param[in] dev  HAL 设备指针
 * @retval 0  MPU6050/MPU6050A 检测成功
 * @retval -1 设备未找到或 ID 不匹配
 */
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

/**
 * @brief  配置 MPU6050 设备寄存器：电源管理、采样率、滤波器、量程
 * @param[in] dev  HAL 设备指针
 * @retval 0  成功
 * @retval -1 配置失败
 */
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

/**
 * @brief  打开 MPU6050 设备并初始化寄存器
 * @param[in] dev    HAL 设备指针
 * @param[in] oflag  打开标志（未使用）
 * @return  mpu6050_init_device 执行结果
 */
int mpu6050_open(struct hal_dev_s *dev, uint16_t oflag)
{
    (void)oflag;
    return mpu6050_init_device(dev);
}

/**
 * @brief  关闭 MPU6050 设备
 * @param[in] dev  HAL 设备指针（未使用）
 * @retval 0  总是成功
 */
int mpu6050_close(struct hal_dev_s *dev)
{
    (void)dev;
    (void)printf("close mpu6050 ok\n");
    return 0;
}

/**
 * @brief  读取 MPU6050 传感器数据（加速度、陀螺仪、温度）
 * @param[in]  dev    HAL 设备指针
 * @param[out] buffer 输出缓冲区（imu_report_s 数组）
 * @param[in]  size   缓冲区总大小
 * @param[in]  pos    读取位置（未使用）
 * @return  累积 I2C 读取字节数
 *
 * @note 加速度单位：g，陀螺仪单位：deg/s，温度单位：degC
 */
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

/**
 * @brief  写 MPU6050 设备（空操作）
 * @param[in] dev    HAL 设备指针（未使用）
 * @param[in] buffer 写数据缓冲区（未使用）
 * @param[in] size   数据大小
 * @param[in] pos    写位置（未使用）
 * @return  返回 size
 */
int mpu6050_write(struct hal_dev_s *dev, const void *buffer, int size, int pos)
{
    (void)dev;
    (void)buffer;
    (void)pos;
    (void)printf("write mpu6050: %d\n", size);
    return size;
}

/**
 * @brief  MPU6050 控制接口（空操作）
 * @param[in] dev  HAL 设备指针（未使用）
 * @param[in] cmd  IOCTL 命令（未使用）
 * @param[in] args 命令参数（未使用）
 * @retval 0  总是成功
 */
int mpu6050_ioctl(struct hal_dev_s *dev, uint8_t cmd, void *args)
{
    (void)dev;
    (void)cmd;
    (void)args;
    (void)printf("ioctl mpu6050 OK\n");
    return 0;
}

/**
 * @brief  注册 MPU6050 设备到 HAL 框架
 * @retval 0  总是成功
 * @note   配置 I2C 地址 0x69，速率 1.2MHz，
 *         默认加速度计量程 ±8g，陀螺仪量程 ±2000deg/s
 */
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
