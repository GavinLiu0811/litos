/**
 * @file    drv_i2c.h
 * @brief   STM32F405 软件 I2C 驱动头文件，定义 I2C 引脚宏和适配器结构体
 * @author  Auto-generated
 * @date    2025-05-01
 *
 * ChangeLog:
 * - 初始版本
 */

#ifndef _DRV_I2C_STM32F4XX_H_
#define _DRV_I2C_STM32F4XX_H_

#include "i2c.h"
#include "drv_gpio.h"

/** @brief I2C1 SCL 引脚配置方案1：PB8 */
#define STM32F4XX_I2C1_SCL_PIN1  {LL_GPIO_PIN_8,  GPIOB,0,LL_AHB1_GRP1_PERIPH_GPIOB}
/** @brief I2C1 SDA 引脚配置方案1：PB9 */
#define STM32F4XX_I2C1_SDA_PIN1  {LL_GPIO_PIN_9,  GPIOB,0,LL_AHB1_GRP1_PERIPH_GPIOB}

/** @brief I2C1 SCL 引脚配置方案2：PB2 */
#define STM32F4XX_I2C1_SCL_PIN2  {LL_GPIO_PIN_2,  GPIOB,0,LL_AHB1_GRP1_PERIPH_GPIOB}
/** @brief I2C1 SDA 引脚配置方案2：PB1 */
#define STM32F4XX_I2C1_SDA_PIN2  {LL_GPIO_PIN_1,  GPIOB,0,LL_AHB1_GRP1_PERIPH_GPIOB}

/** @brief I2C2 SCL 引脚配置方案1：PB10 */
#define STM32F4XX_I2C2_SCL_PIN1  {LL_GPIO_PIN_10, GPIOB,0,LL_AHB1_GRP1_PERIPH_GPIOB}
/** @brief I2C2 SDA 引脚配置方案1：PB11 */
#define STM32F4XX_I2C2_SDA_PIN1  {LL_GPIO_PIN_11, GPIOB,0,LL_AHB1_GRP1_PERIPH_GPIOB}

/**
 * @brief STM32F405 软件 I2C 适配器结构体
 */
struct stm32f4xx_i2c_adapter{
	struct stm32f4xx_gpio_s 	*sda;       /**< SDA 引脚描述指针 */
	struct stm32f4xx_gpio_s 	*scl;       /**< SCL 引脚描述指针 */
	uint32_t delay_num;                     /**< 延时计数（影响 I2C 速率） */
};

/**
 * @brief  注册软件 I2C 适配器到 LiteOS I2C 框架
 * @param[in] bus_id   I2C 总线编号
 * @param[in] adapter  I2C 适配器实例
 * @param[in] i2c      STM32 软件 I2C 私有数据
 * @retval 0  注册成功
 */
int stm32f4xx_i2c_register(int bus_id,struct lt_i2c_adapter_s *adapter, struct stm32f4xx_i2c_adapter *i2c);

#endif /* _DRV_I2C_STM32F4XX_H_ */
