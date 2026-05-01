/**
 * @file    VEML6040.c
 * @brief   VEML6040 RGBW 颜色传感器 I2C 驱动
 * @author  litos Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - v1.0: 初始版本
 *
 * @details VEML6040 是 Vishay 出品的 RGBW 颜色传感器，
 *          支持 I2C 接口。本驱动提供传感器初始化、
 *          RGBC（红/绿/蓝/白）通道数据读取功能。
 */

#include "i2c.h"
#include <stdbool.h>
#include <stdint.h>
#include "device_types.h"
#include "litos.h"

/** @brief VEML6040 I2C 设备地址 */
#define VEML6040_I2C_ADDRESS    0x10U

/** @name Register Addresses */
/** @{ */
enum {
    VEML_REG_CONFIG       = 0x00U, /**< 配置寄存器 */
    VEML_REG_R_DATA       = 0x08U, /**< 红色通道数据 */
    VEML_REG_G_DATA       = 0x09U, /**< 绿色通道数据 */
    VEML_REG_B_DATA       = 0x0AU, /**< 蓝色通道数据 */
    VEML_REG_W_DATA       = 0x0BU, /**< 白色通道数据 */
};
/** @} */

/** @name Integration Times */
/** @{ */
enum {
    VEML_BIT_IT_40MS      = 0x00U, /**< 积分时间 40ms */
    VEML_BIT_IT_80MS      = 0x10U, /**< 积分时间 80ms */
    VEML_BIT_IT_160MS     = 0x20U, /**< 积分时间 160ms */
    VEML_BIT_IT_320MS     = 0x30U, /**< 积分时间 320ms */
    VEML_BIT_IT_640MS     = 0x40U, /**< 积分时间 640ms */
    VEML_BIT_IT_1280MS    = 0x50U, /**< 积分时间 1280ms */
};
/** @} */

/** @name Control Bits */
/** @{ */
enum {
    VEML_BIT_TRIG         = 0x04U, /**< 触发测量 */
    VEML_BIT_MODE_AUTO    = 0x00U, /**< 自动模式 */
    VEML_BIT_MODE_FORCE   = 0x01U, /**< 强制模式 */
    VEML_BIT_COLOR_EN     = 0x00U, /**< 颜色传感器使能 */
    VEML_BIT_COLOR_DIS    = 0x01U, /**< 颜色传感器禁用 */
};
/** @} */

/**
 * @brief  初始化 VEML6040 颜色传感器：配置积分时间
 * @param[in] dev  LT 设备指针
 * @retval 0  成功
 * @retval -1 I2C 配置写入失败
 */
static int32_t veml6040_init(struct lt_dev_s *dev)
{
    uint8_t command[2] = {0U};
    int32_t ret;

    command[0] = (uint8_t)(VEML_BIT_IT_40MS | 0x06U);
    ret = lt_i2c_write_to_addr(dev, (uint8_t)VEML_REG_CONFIG, &command, 2);
    if (ret > 0) {
        ret = 0;
    } else {
        ret = -1;
    }

    return ret;
}

/**
 * @brief  打开 VEML6040 设备
 * @param[in] dev    LT 设备指针（未使用）
 * @param[in] oflag  打开标志（未使用）
 * @retval 0  总是成功
 */
static int32_t veml6040_open(struct lt_dev_s *dev, uint16_t oflag)
{
    (void)dev;
    (void)oflag;
    return 0;
}

/**
 * @brief  读取 VEML6040 四通道（R/G/B/W）颜色数据
 * @param[in]  dev    LT 设备指针
 * @param[out] buffer 输出缓冲区（brightness_report_s）
 * @param[in]  size   缓冲区大小
 * @param[in]  pos    读取位置（未使用）
 * @return  成功返回 brightness_report_s 大小，失败返回 -1
 *
 * @note b[0]=R, b[1]=G, b[2]=B, b[3]=W
 */
static int32_t veml6040_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos)
{
    /* cppcheck-suppress misra-c2012-11.5 */
    struct brightness_report_s *report = (struct brightness_report_s *)buffer;
    uint16_t ret_val;
    uint8_t  buf[2];
    int32_t result;

    (void)pos;

    if (size < (int32_t)sizeof(struct brightness_report_s)) {
        result = -1;
    } else {
        (void)lt_i2c_read_from_addr(dev, (uint8_t)VEML_REG_R_DATA, buf, 2);
        ret_val = ((uint16_t)buf[1] << 8U) | (uint16_t)buf[0];
        report->b[0] = (float)ret_val;

        (void)lt_i2c_read_from_addr(dev, (uint8_t)VEML_REG_G_DATA, buf, 2);
        ret_val = ((uint16_t)buf[1] << 8U) | (uint16_t)buf[0];
        report->b[1] = (float)ret_val;

        (void)lt_i2c_read_from_addr(dev, (uint8_t)VEML_REG_B_DATA, buf, 2);
        ret_val = ((uint16_t)buf[1] << 8U) | (uint16_t)buf[0];
        report->b[2] = (float)ret_val;

        (void)lt_i2c_read_from_addr(dev, (uint8_t)VEML_REG_W_DATA, buf, 2);
        ret_val = ((uint16_t)buf[1] << 8U) | (uint16_t)buf[0];
        report->b[3] = (float)ret_val;

        buf[0] = (uint8_t)(VEML_BIT_IT_40MS | 0x06U);
        buf[1] = 0U;

        (void)lt_i2c_write_to_addr(dev, (uint8_t)VEML_REG_CONFIG, &buf, 2);

        result = (int32_t)sizeof(struct brightness_report_s);
    }

    return result;
}

/** @brief VEML6040 I2C 设备静态实例 */
static struct lt_i2c_dev_s veml6040;

/**
 * @brief  注册 VEML6040 I2C 设备
 * @retval 0  总是成功
 * @note   配置 I2C 地址 0x10，速率 20kHz
 */
/* cppcheck-suppress misra-c2012-8.4 */
int32_t veml6040_register(void)
{
    veml6040.port      = 0U;
    veml6040.address   = VEML6040_I2C_ADDRESS;
    { unsigned int tmp = (unsigned int)LT_I2C_WR | (unsigned int)LT_I2C_RD; veml6040.cfg.flags = (uint8_t)tmp; }
    veml6040.cfg.speed = 20000U;
    veml6040.cfg.width = 8U;

    veml6040.dev.init  = veml6040_init;
    veml6040.dev.open  = veml6040_open;
    veml6040.dev.read  = veml6040_read;

    return i2c_device_register(&veml6040, "veml6040", O_RDONLY | LT_DEVICE_FLAG_STANDALONE);
}
