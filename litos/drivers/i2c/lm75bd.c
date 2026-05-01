/**
 * @file    lm75bd.c
 * @brief   LM75BD 温度传感器 I2C 驱动
 * @author  litos Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - v1.0: 初始版本
 *
 * @details LM75BD 是数字温度传感器，精度 0.125°C，
 *          通过 I2C 接口通信。本驱动提供温度数据读取功能。
 */

#include "i2c.h"
#include <stdbool.h>
#include <stdint.h>
#include "device_types.h"
#include "litos.h"

/** @name Register Addresses */
/** @{ */
enum {
    LM75BD_I2C_ADDRESS = 0x48U, /**< I2C 设备地址 */
    LM75BD_REG_TEMP    = 0x00U, /**< 温度寄存器 */
    LM75BD_REG_CONF    = 0x01U, /**< 配置寄存器 */
    LM75BD_REG_THYST   = 0x02U, /**< 滞后阈值寄存器 */
    LM75BD_REG_TOS     = 0x03U, /**< 过热关断阈值寄存器 */
};
/** @} */

/**
 * @brief  LM75BD 传感器初始化：读取配置寄存器确认通信正常
 * @param[in] dev  LT 设备指针
 * @retval 0  成功
 * @retval -1 I2C 通信失败
 */
static int32_t lm75bd_init(struct lt_dev_s *dev)
{
    unsigned char buf;
    int32_t ret;

    buf = 0x00U;
    ret = (int32_t)lt_i2c_read_from_addr(dev, (uint8_t)LM75BD_REG_CONF, &buf, 1);
    if (ret > 0) {
        (void)lsh_printf("lm75 detected\r\n");
        ret = 0;
    } else {
        (void)lsh_printf("lm75 init failed\r\n");
        ret = -1;
    }

    return ret;
}

/**
 * @brief  打开 LM75BD 设备
 * @param[in] dev    LT 设备指针（未使用）
 * @param[in] oflag  打开标志（未使用）
 * @retval 0  总是成功
 */
static int32_t lm75bd_open(struct lt_dev_s *dev, uint16_t oflag)
{
    (void)dev;
    (void)oflag;

    return 0;
}

/**
 * @brief  读取 LM75BD 温度传感器数据
 * @param[in]  dev    LT 设备指针
 * @param[out] buffer 输出缓冲区（temperature_report_s）
 * @param[in]  size   缓冲区大小
 * @param[in]  pos    读取位置（未使用）
 * @return  成功返回 temperature_report_s 大小，失败返回 -1
 *
 * @note 温度分辨率 0.125°C，11-bit 有符号数据
 */
static int32_t lm75bd_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos)
{
    /* cppcheck-suppress misra-c2012-11.5 */
    struct temperature_report_s *report = (struct temperature_report_s *)buffer;
    unsigned char buf[2] = {0U};
    int32_t ret;
    uint16_t sensor_result;

    (void)pos;

    if (size < (int32_t)sizeof(struct temperature_report_s)) {
        ret = -1;
    } else if (lt_i2c_read_from_addr(dev, (uint8_t)LM75BD_REG_TEMP, &buf, 2) > 0) {
        sensor_result = ((uint16_t)buf[0] << 8U) | (uint16_t)buf[1];
        sensor_result = (uint16_t)(sensor_result >> 5U);

        if ((sensor_result & 0x0400U) != 0U) {
            uint16_t neg_val = (~(sensor_result & 0x03FFU)) + 1U;
            report->temperature = -((float)neg_val * 0.125f);
        } else {
            report->temperature = (float)sensor_result * 0.125f;
        }
        ret = (int32_t)sizeof(struct temperature_report_s);
    } else {
        ret = 0;
    }

    return ret;
}

/** @brief LM75BD I2C 设备静态实例 */
static struct lt_i2c_dev_s lm75bd;

/**
 * @brief  注册 LM75BD I2C 设备
 * @retval 0  总是成功
 * @note   配置 I2C 地址 0x48，速率 10kHz
 */
/* cppcheck-suppress misra-c2012-8.4 */
int32_t lm75bd_register(void)
{
    lm75bd.port      = 0U;
    lm75bd.address   = (uint8_t)LM75BD_I2C_ADDRESS;
    { unsigned int tmp = (unsigned int)LT_I2C_WR | (unsigned int)LT_I2C_RD; lm75bd.cfg.flags = (uint8_t)tmp; }
    lm75bd.cfg.speed = 10000U;
    lm75bd.cfg.width = 8U;

    lm75bd.dev.init  = lm75bd_init;
    lm75bd.dev.open  = lm75bd_open;
    lm75bd.dev.read  = lm75bd_read;

    return i2c_device_register(&lm75bd, "lm75bd", O_RDWR | LT_DEVICE_FLAG_STANDALONE);
}
