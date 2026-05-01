/**
 * @file    drv_gpio.h
 * @brief   STM32F405 GPIO 驱动头文件，定义 GPIO 引脚映射结构体
 * @author  Auto-generated
 * @date    2025-05-01
 *
 * ChangeLog:
 * - 初始版本
 */

#ifndef _DRV_GPIO_STM32F4XX_H_
#define _DRV_GPIO_STM32F4XX_H_

#include "stm32f4xx_ll_gpio.h"

/**
 * @brief STM32F405 GPIO 引脚描述结构体
 */
struct stm32f4xx_gpio_s{
	uint32_t      pin;        /**< 引脚编号（如 LL_GPIO_PIN_0） */
	GPIO_TypeDef* port;       /**< GPIO 端口基地址 */
	uint32_t      alternate;  /**< 复用功能编号 */
	uint32_t      clock;      /**< 时钟使能标志（如 LL_AHB1_GRP1_PERIPH_GPIOA） */
};


#endif /* _DRV_GPIO_STM32F4XX_H_ */
