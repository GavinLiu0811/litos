/**
 * @file    ist8310.c
 * @brief   IST8310 磁力计传感器 I2C 驱动
 * @author  litos Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - v1.0: 初始版本
 *
 * @details IST8310 是三轴磁力计传感器，支持 I2C 接口。
 *          本驱动提供设备初始化、ID 验证、磁场测量和温度读取功能。
 */

#include "i2c.h"
#include <stdbool.h>
#include <stdint.h>
#include <device_types.h>
#include "litos.h"

/** @name Register Addresses */
/** @{ */
enum {
    IST8310_WHO_AM_I           = 0x00U, /**< WHO_AM_I 寄存器地址 */
    IST8310_WHO_AM_I_VALUE     = 0x10U, /**< WHO_AM_I 预期值 */
    IST8310_STATUS_REGISTER1   = 0x02U, /**< 状态寄存器 1 */
    IST8310_OUTPUT_VALUE_X_L   = 0x03U, /**< X 轴低字节 */
    IST8310_OUTPUT_VALUE_X_H   = 0x04U, /**< X 轴高字节 */
    IST8310_OUTPUT_VALUE_Y_L   = 0x05U, /**< Y 轴低字节 */
    IST8310_OUTPUT_VALUE_Y_H   = 0x06U, /**< Y 轴高字节 */
    IST8310_OUTPUT_VALUE_Z_L   = 0x07U, /**< Z 轴低字节 */
    IST8310_OUTPUT_VALUE_Z_H   = 0x08U, /**< Z 轴高字节 */
    IST8310_STATUS_REGISTER2   = 0x09U, /**< 状态寄存器 2 */
    IST8310_CONTROL_REGISTER1  = 0x0AU, /**< 控制寄存器 1 */
    IST8310_CONTROL_REGISTER2  = 0x0BU, /**< 控制寄存器 2 */
    IST8310_STR                = 0x0CU, /**< 自检寄存器 */
    IST8310_OUTPUT_VALUE_T_L   = 0x1CU, /**< 温度低字节 */
    IST8310_OUTPUT_VALUE_T_H   = 0x1DU, /**< 温度高字节 */
    IST8310_CONTROL_REGISTER3  = 0x41U, /**< 控制寄存器 3 */
    IST8310_CONTROL_REGISTER4  = 0x42U, /**< 控制寄存器 4 */
};
/** @} */

/** @name Status Register 1 Bits */
/** @{ */
enum {
    STAT1_DRDY = (1U << 0U), /**< 数据就绪标志 */
    STAT1_DRO  = (1U << 1U), /**< 数据溢出标志 */
};
/** @} */

/** @name Status Register 2 Bits */
/** @{ */
enum {
    STAT2_INT = (1U << 3U), /**< 中断标志 */
};
/** @} */

/** @name Control Register 1 Bits */
/** @{ */
enum {
    CTRL1_MODE_STDBY  = (0U << 0U), /**< 待机模式 */
    CTRL1_MODE_SINGLE = (1U << 0U), /**< 单次测量模式 */
};
/** @} */

/** @name Control Register 2 Bits */
/** @{ */
enum {
    CTRL2_SRST = (1U << 0U), /**< 软复位 */
    CTRL2_DRP  = (1U << 2U), /**< 数据就绪极性 */
    CTRL2_DREN = (1U << 3U), /**< 数据就绪使能 */
};
/** @} */

/** @name Self-Test */
/** @{ */
enum {
    STR_SELF_TEST_ON  = (1U << 6U), /**< 开启自检 */
    STR_SELF_TEST_OFF = (0U << 6U), /**< 关闭自检 */
};
/** @} */

/** @name Control Register 3 Sample Averaging */
/** @{ */
enum {
    CTRL3_SAMPLEAVG_16 = 0x24U, /**< 16 次平均 */
    CTRL3_SAMPLEAVG_8  = 0x1BU, /**< 8 次平均 */
    CTRL3_SAMPLEAVG_4  = 0x12U, /**< 4 次平均 */
    CTRL3_SAMPLEAVG_2  = 0x09U, /**< 2 次平均 */
    CTRL3_SAMPLEAVG_0  = 0x00U, /**< 无平均 */
};
/** @} */

/** @name Control Register 4 */
/** @{ */
enum {
    CTRL4_SRPD = 0xC0U, /**< 睡眠复位后拉低 */
};
/** @} */

/* Forward declarations for functions not visible to cppcheck */
int32_t i2c_transfer(struct lt_dev_s *dev, struct lt_i2c_msg_s *msg, uint16_t count);

/**
 * @brief  IST8310 传感器初始化：检测 ID 并配置控制寄存器
 * @param[in] dev  LT 设备指针
 * @retval 0  成功
 * @retval -1 ID 不匹配或初始化失败
 */
static int32_t ist8310_init(struct lt_dev_s *dev)
{
    uint8_t reg_val;
    struct lt_i2c_msg_s msg;
    int32_t ret;

    reg_val = (uint8_t)IST8310_WHO_AM_I;
    msg.buff = &reg_val;
    msg.length = 1U;
    msg.flags = (uint16_t)LT_I2C_WR;
    (void)i2c_transfer(dev, &msg, 1);
    lt_msleep(10U);

    msg.buff = &reg_val;
    msg.length = 1U;
    msg.flags = (uint16_t)LT_I2C_RD;
    (void)i2c_transfer(dev, &msg, 1);

    if (reg_val != (uint8_t)IST8310_WHO_AM_I_VALUE) {
        ret = -1;
    } else {
        reg_val = (uint8_t)CTRL4_SRPD;
        (void)lt_i2c_write_to_addr(dev, (uint8_t)IST8310_CONTROL_REGISTER4, &reg_val, 1);
        lt_msleep(10U);
        reg_val = (uint8_t)CTRL1_MODE_SINGLE;
        (void)lt_i2c_write_to_addr(dev, (uint8_t)IST8310_CONTROL_REGISTER1, &reg_val, 1);
        reg_val = (uint8_t)CTRL3_SAMPLEAVG_0;
        (void)lt_i2c_write_to_addr(dev, (uint8_t)IST8310_CONTROL_REGISTER3, &reg_val, 1);
        ret = 0;
    }

    return ret;
}

/**
 * @brief  打开 IST8310 设备
 * @param[in] dev    LT 设备指针（未使用）
 * @param[in] oflag  打开标志（未使用）
 * @retval 0  总是成功
 */
static int32_t ist8310_open(struct lt_dev_s *dev, uint16_t oflag)
{
    (void)dev;
    (void)oflag;
    return 0;
}

/**
 * @brief  从 IST8310 读取三轴磁力计数据和温度
 * @param[in]  dev    LT 设备指针
 * @param[out] buffer 输出缓冲区（mag_report_s 结构体）
 * @param[in]  size   缓冲区大小
 * @param[in]  pos    读取位置（未使用）
 * @return  成功返回 size，失败返回 -1
 *
 * @note 坐标映射：data[0]=Y, data[1]=X, data[2]=Z
 *       灵敏度：3.0 mG/LSB，温度：0.1 degC/LSB
 */
static int32_t ist8310_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos)
{
    /* cppcheck-suppress misra-c2012-11.5 */
    struct mag_report_s *data = (struct mag_report_s *)buffer;
    uint8_t buff[6];
    int16_t temp;
    int32_t ret;

    (void)pos;

    if (size < (int32_t)sizeof(struct mag_report_s)) {
        ret = -1;
    } else {
        uint16_t raw_val;

        (void)lt_i2c_read_from_addr(dev, (uint8_t)IST8310_STATUS_REGISTER1, buff, 1);

        (void)lt_i2c_read_from_addr(dev, (uint8_t)IST8310_OUTPUT_VALUE_X_L, buff, 6);
        raw_val = ((uint16_t)buff[1] << 8U) | (uint16_t)buff[0];
        temp = (int16_t)raw_val;
        data->data[1] = -(float)temp * 3.0f;
        raw_val = ((uint16_t)buff[3] << 8U) | (uint16_t)buff[2];
        temp = (int16_t)raw_val;
        data->data[0] = -(float)temp * 3.0f;
        raw_val = ((uint16_t)buff[5] << 8U) | (uint16_t)buff[4];
        temp = (int16_t)raw_val;
        data->data[2] = (float)temp * 3.0f;
        (void)lt_i2c_read_from_addr(dev, (uint8_t)IST8310_OUTPUT_VALUE_T_L, buff, 2);
        raw_val = ((uint16_t)buff[1] << 8U) | (uint16_t)buff[0];
        temp = (int16_t)raw_val;
        data->temperature = (float)temp * 0.1f;

        buff[0] = (uint8_t)CTRL1_MODE_SINGLE;
        (void)lt_i2c_write_to_addr(dev, (uint8_t)IST8310_CONTROL_REGISTER1, buff, 1);

        ret = size;
    }

    return ret;
}

/**
 * @brief  写 IST8310 设备（空操作）
 * @param[in] dev    LT 设备指针（未使用）
 * @param[in] buffer 写数据（未使用）
 * @param[in] size   数据大小
 * @param[in] pos    写位置（未使用）
 * @return  返回 size
 */
static int32_t ist8310_write(struct lt_dev_s *dev, const void *buffer, int32_t size, int32_t pos)
{
    (void)dev;
    (void)buffer;
    (void)pos;
    return size;
}

/**
 * @brief  IST8310 控制接口（空操作）
 * @param[in] dev  LT 设备指针（未使用）
 * @param[in] cmd  IOCTL 命令（未使用）
 * @param[in] args 命令参数（未使用）
 * @retval 0  总是成功
 */
static int32_t ist8310_ioctl(struct lt_dev_s *dev, uint8_t cmd, void *args)
{
    (void)dev;
    (void)cmd;
    (void)args;
    return 0;
}

/**
 * @brief  关闭 IST8310 设备
 * @param[in] dev  LT 设备指针（未使用）
 * @retval 0  总是成功
 */
static int32_t ist8310_close(struct lt_dev_s *dev)
{
    (void)dev;
    return 0;
}

/** @brief IST8310 I2C 设备静态实例 */
static struct lt_i2c_dev_s ist8310;

/**
 * @brief  注册 IST8310 I2C 设备
 * @retval 0  总是成功
 * @note   配置 I2C 地址 0x0C，速率 100kHz
 */
/* cppcheck-suppress misra-c2012-8.4 */
int32_t ist8310_register(void)
{
    ist8310.port      = 0U;
    ist8310.address   = 0x0CU;
    { unsigned int tmp = (unsigned int)LT_I2C_WR | (unsigned int)LT_I2C_RD; ist8310.cfg.flags = (uint8_t)tmp; }
    ist8310.cfg.speed = 100000U;
    ist8310.cfg.width = 8U;

    ist8310.dev.init  = ist8310_init;
    ist8310.dev.open  = ist8310_open;
    ist8310.dev.close = ist8310_close;
    ist8310.dev.read  = ist8310_read;
    ist8310.dev.write = ist8310_write;
    ist8310.dev.ioctl = ist8310_ioctl;

    return i2c_device_register(&ist8310, "ist8310", O_RDWR | LT_DEVICE_FLAG_STANDALONE);
}
