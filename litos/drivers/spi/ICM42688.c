/**
 * @file ICM42688.c
 * @brief ICM-42688 SPI 六轴 IMU 传感器驱动
 * @author litos
 * @date 2021
 *
 * ChangeLog:
 * - 2021: Initial version
 *
 * 本驱动从 ICM-40609D 基础代码适配而来，
 * 通过 SPI 接口与 ICM-42688 IMU 通信，
 * 支持 FIFO 模式读取加速度计、陀螺仪和温度数据。
 */

#include "spi.h"
#include "device_types.h"
#include "litos.h"
#include "string.h"

/**
 * @defgroup ICM42688_WHOAMI ICM42688 WHOAMI
 * @brief ICM-42688 WHOAMI 值
 * @{
 */
enum { ICM_42688_WHOAMI_VALUE = 0x47U };
/** @} */

/**
 * @defgroup ICM42688_Registers ICM42688 Register Addresses
 * @brief Bank0 寄存器地址定义
 * @{
 */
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

/** @} */

/**
 * @defgroup ICM42688_Misc ICM42688 Miscellaneous
 * @brief 杂项常量定义
 * @{
 */
enum {
    ICM_INT_STATUS_BIT_FIFO_FULL_INT = 0x02U, /**< FIFO 满中断标志位 */
    ICM_FIFO_SIZE = 2048                     /**< FIFO 大小（字节） */
};

/** @} */

/**
 * @brief IMU 配置结构体
 *
 * 存储加速度计和陀螺仪的量程及比例因子。
 */
struct imu_config_s {
    float acc_range;   /**< 加速度计量程 (G) */
    float gyro_range;  /**< 陀螺仪量程 (dps) */
    float acc_scale;   /**< 加速度计比例因子 */
    float gyro_scale;  /**< 陀螺仪比例因子 */
};

/**
 * @brief ICM FIFO 数据包结构体（Packet 3 格式）
 *
 * 包含加速度计、陀螺仪、温度和时间戳数据。
 * 使用 packed 属性确保与硬件寄存器布局一致。
 */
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

/**
 * @brief ICM FIFO 缓冲区结构体
 *
 * 包含多个 FIFO 数据包，使用 packed 属性确保与硬件布局一致。
 */
struct __attribute__((packed)) icm_fifo_buffer_s {
    struct icm_fifo_packet_s packets[ICM_FIFO_SIZE / sizeof(struct icm_fifo_packet_s)]; /**< FIFO 数据包数组 */
};

#pragma cppcheck_suppress misra-c2012-8.4
static struct icm_fifo_buffer_s icm_fifo_data;

/* Forward declarations */
/**
 * @brief 向 ICM-42688 寄存器写入一个字节
 * @param[in] dev LT 设备指针
 * @param[in] reg 寄存器地址
 * @param[in] val 要写入的值
 */
static void icm_42688_register_write(struct lt_dev_s *dev, uint8_t reg, uint8_t val);
/**
 * @brief 从 ICM-42688 寄存器读取一个字节
 * @param[in]  dev LT 设备指针
 * @param[in]  reg 寄存器地址
 * @param[out] val 读取的值
 */
static void icm_42688_register_read(struct lt_dev_s *dev, uint8_t reg, uint8_t *val);
/**
 * @brief 从 ICM-42688 连续读取多个字节
 * @param[in]  dev  LT 设备指针
 * @param[in]  reg  起始寄存器地址
 * @param[out] buff 读取数据缓冲区
 * @param[in]  num  要读取的字节数
 */
static void icm_42688_multibytes_read(struct lt_dev_s *dev, uint8_t reg, uint8_t *buff, int32_t num);
/**
 * @brief 初始化 ICM-42688 传感器
 * @param[in] dev LT 设备指针
 * @return 0 成功, -1 失败
 */
static int32_t icm_42688_init(struct lt_dev_s *dev);
/**
 * @brief 打开 ICM-42688 设备
 * @param[in] dev   LT 设备指针
 * @param[in] oflag 打开标志
 * @return 0 成功
 */
static int32_t icm_42688_open(struct lt_dev_s *dev, uint16_t oflag);
/**
 * @brief 读取 ICM-42688 FIFO 数据并进行平均
 * @param[in]  dev    LT 设备指针
 * @param[out] buffer 数据缓冲区
 * @param[in]  size   缓冲区大小
 * @param[in]  pos    读取位置
 * @return 成功返回 sizeof(imu_report_s), 错误返回 -1
 */
static int32_t icm_42688_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos);
/**
 * @brief 注册 ICM-42688 SPI 设备
 */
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

/**
 * @brief 从 ICM-42688 寄存器读取一个字节
 * @param[in]  dev LT 设备指针
 * @param[in]  reg 寄存器地址
 * @param[out] val 读取的值
 */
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

/**
 * @brief 从 ICM-42688 连续读取多个字节
 * @param[in]  dev  LT 设备指针
 * @param[in]  reg  起始寄存器地址
 * @param[out] buff 读取数据缓冲区
 * @param[in]  num  要读取的字节数
 */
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

/**
 * @brief 初始化 ICM-42688 传感器
 *
 * 执行软复位、读取 WHOAMI 校验芯片 ID、
 * 配置电源管理、陀螺仪和加速度计量程/ODR、FIFO 模式。
 * @param[in] dev LT 设备指针
 * @return 0 成功, -1 失败
 */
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

/**
 * @brief 打开 ICM-42688 设备（复位 FIFO）
 * @param[in] dev   LT 设备指针
 * @param[in] oflag 打开标志
 * @return 0 成功
 */
static int32_t icm_42688_open(struct lt_dev_s *dev, uint16_t oflag)
{
    uint8_t val;
    (void)oflag;

    icm_42688_register_read(dev, (uint8_t)ICM_BANK0_REG_DEVICE_SIGNAL_PATH_RESET, &val);
    val = (uint8_t)(val | 0x02U);
    icm_42688_register_write(dev, (uint8_t)ICM_BANK0_REG_DEVICE_SIGNAL_PATH_RESET, val);
    return 0;
}

/**
 * @brief 读取 ICM-42688 FIFO 数据并进行平均
 *
 * 从 FIFO 中读取多个有效数据包，对加速度和陀螺仪数据进行
 * 累加平均后输出一个 IMU 报告。
 * @param[in]  dev    LT 设备指针
 * @param[out] buffer IMU 报告缓冲区
 * @param[in]  size   缓冲区大小
 * @param[in]  pos    读取位置（未使用）
 * @return 成功返回 sizeof(imu_report_s), size 不足返回 -1
 */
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

/**
 * @brief 注册 ICM-42688 SPI 设备
 *
 * 初始化 SPI 总线配置和 IMU 量程比例因子，
 * 然后通过 SPI 设备管理框架注册设备。
 */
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
