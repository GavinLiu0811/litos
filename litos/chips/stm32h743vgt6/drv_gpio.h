/**
 * @file    drv_gpio.h
 * @brief   STM32H743VGT6 GPIO 驱动头文件
 * @author  LitOS Team
 * @date    2024
 *
 * @details 定义 GPIO 引脚配置结构体 stm32h7xx_gpio_s，包含引脚号、端口、
 *          复用功能和时钟信息。供串口、SPI、PWM 等外设驱动复用。
 */

#ifndef _DRV_GPIO_H_
#define _DRV_GPIO_H_

#include "stm32h7xx_ll_gpio.h"
#include "stm32h7xx_ll_bus.h"
#include "device_types.h"

/**
 * @brief STM32H7 系列 GPIO 引脚配置结构体
 *
 * 描述一个 GPIO 引脚的完整配置信息，用于复用功能映射和时钟使能。
 */
struct stm32h7xx_gpio_s{
	uint32_t      pin;        /**< GPIO 引脚号 (LL_GPIO_PIN_x) */
	GPIO_TypeDef* port;       /**< GPIO 端口基址 (GPIOA ~ GPIOF 等) */
	uint32_t      alternate;  /**< 复用功能编号 (LL_GPIO_AF_x) */
	uint32_t      clock;      /**< AHB4 时钟使能掩码 (LL_AHB4_GRP1_PERIPH_GPIOx) */
};

#endif /* _DRV_GPIO_H_ */
