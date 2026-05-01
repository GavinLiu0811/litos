/**
 * @file    drv_spi.h
 * @brief   STM32F405 SPI 驱动头文件，定义引脚宏和适配器结构体
 * @author  Auto-generated
 * @date    2025-05-01
 *
 * ChangeLog:
 * - 初始版本
 */

#ifndef _DRV_SPI_STM32F4XX_H_
#define _DRV_SPI_STM32F4XX_H_

#include "stm32f4xx_ll_gpio.h"
#include "spi.h"
#include "drv_gpio.h"

/** @name SPI1 引脚宏定义 */
/** @{ */
#define STM32F4XX_SPI1_MOSI_PIN1  {LL_GPIO_PIN_5, GPIOA,LL_GPIO_AF_5,LL_AHB1_GRP1_PERIPH_GPIOA}
#define STM32F4XX_SPI1_MISO_PIN1  {LL_GPIO_PIN_6, GPIOA,LL_GPIO_AF_5,LL_AHB1_GRP1_PERIPH_GPIOA}
#define STM32F4XX_SPI1_SCK_PIN1   {LL_GPIO_PIN_7, GPIOA,LL_GPIO_AF_5,LL_AHB1_GRP1_PERIPH_GPIOA}
/** @} */

/** @name SPI2 引脚宏定义 */
/** @{ */
#define STM32F4XX_SPI2_MOSI_PIN1  {LL_GPIO_PIN_13, GPIOB,LL_GPIO_AF_5,LL_AHB1_GRP1_PERIPH_GPIOB}
#define STM32F4XX_SPI2_MISO_PIN1  {LL_GPIO_PIN_14, GPIOB,LL_GPIO_AF_5,LL_AHB1_GRP1_PERIPH_GPIOB}
#define STM32F4XX_SPI2_SCK_PIN1   {LL_GPIO_PIN_15, GPIOB,LL_GPIO_AF_5,LL_AHB1_GRP1_PERIPH_GPIOB}
/** @} */

/** @name SPI 外设配置宏 */
/** @{ */
#define STM32F4XX_SPI1_DATA       {SPI1, LL_APB2_GRP1_PERIPH_SPI1, LL_APB2_GRP1_EnableClock, NULL, NULL, NULL, 42000000}
#define STM32F4XX_SPI2_DATA       {SPI2, LL_APB1_GRP1_PERIPH_SPI2, LL_APB1_GRP1_EnableClock, NULL, NULL, NULL, 21000000}
/** @} */

/**
 * @brief STM32F405 SPI 适配器数据结构
 */
struct stm32f4xx_spi_adapter_s{
	SPI_TypeDef*             	SPIx;          /**< SPI 外设基地址 */
    uint32_t                    clock;          /**< 时钟使能标志 */
	void                        (*enable_clock)(uint32_t Periphs); /**< 时钟使能函数指针 */
	struct stm32f4xx_gpio_s     *mosi;          /**< MOSI 引脚描述指针 */
	struct stm32f4xx_gpio_s     *miso;          /**< MISO 引脚描述指针 */
	struct stm32f4xx_gpio_s     *sck;           /**< SCK 引脚描述指针 */
	uint32_t                    max_speed;      /**< 支持的最大速率 (Hz) */
};

/**
 * @brief  注册 SPI 适配器到 LiteOS SPI 框架
 * @param[in] bus_id         SPI 总线编号
 * @param[in] adapter        LiteOS SPI 适配器实例
 * @param[in] adapter_data   STM32 SPI 适配器私有数据
 * @retval 0  注册成功
 */
int32_t stm32f4xx_spi_register(int32_t bus_id,struct lt_spi_adapter_s *adapter,struct stm32f4xx_spi_adapter_s *adapter_data);

#endif /* _DRV_SPI_STM32F4XX_H_ */
