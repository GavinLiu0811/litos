/**
 * @file    drv_spi.h
 * @brief   STM32H743VGT6 硬件 SPI 驱动头文件
 * @author  LitOS Team
 * @date    2024
 *
 * @details 使用 STM32H7 LL 库驱动硬件 SPI 外设。
 *          支持 SPI1/SPI3/SPI4 的引脚预定义和完整配置数据宏。
 */

#ifndef _DRV_SPI_STM32H7XX_H_
#define _DRV_SPI_STM32H7XX_H_

#include "stm32h7xx_ll_gpio.h"
#include "spi.h"
#include "drv_gpio.h"

/* SPI 引脚预定义宏 */

/** @brief SPI1 MOSI 引脚定义：PA7, AF5 */
#define STM32H7XX_SPI1_MOSI_PIN1  {LL_GPIO_PIN_7, GPIOA,LL_GPIO_AF_5,LL_AHB4_GRP1_PERIPH_GPIOA}
/** @brief SPI1 MISO 引脚定义：PA6, AF5 */
#define STM32H7XX_SPI1_MISO_PIN1  {LL_GPIO_PIN_6, GPIOA,LL_GPIO_AF_5,LL_AHB4_GRP1_PERIPH_GPIOA}
/** @brief SPI1 SCK 引脚定义：PA5, AF5 */
#define STM32H7XX_SPI1_SCK_PIN1   {LL_GPIO_PIN_5, GPIOA,LL_GPIO_AF_5,LL_AHB4_GRP1_PERIPH_GPIOA}

/** @brief SPI3 MOSI 引脚定义：PC12, AF6 */
#define STM32H7XX_SPI3_MOSI_PIN1  {LL_GPIO_PIN_12, GPIOC,LL_GPIO_AF_6,LL_AHB4_GRP1_PERIPH_GPIOC}
/** @brief SPI3 MISO 引脚定义：PC11, AF6 */
#define STM32H7XX_SPI3_MISO_PIN1  {LL_GPIO_PIN_11, GPIOC,LL_GPIO_AF_6,LL_AHB4_GRP1_PERIPH_GPIOC}
/** @brief SPI3 SCK 引脚定义：PC10, AF6 */
#define STM32H7XX_SPI3_SCK_PIN1   {LL_GPIO_PIN_10, GPIOC,LL_GPIO_AF_6,LL_AHB4_GRP1_PERIPH_GPIOC}

/** @brief SPI4 MOSI 引脚定义：PE6, AF5 */
#define STM32H7XX_SPI4_MOSI_PIN1  {LL_GPIO_PIN_6, GPIOE,LL_GPIO_AF_5,LL_AHB4_GRP1_PERIPH_GPIOE}
/** @brief SPI4 MISO 引脚定义：PE5, AF5 */
#define STM32H7XX_SPI4_MISO_PIN1  {LL_GPIO_PIN_5, GPIOE,LL_GPIO_AF_5,LL_AHB4_GRP1_PERIPH_GPIOE}
/** @brief SPI4 SCK 引脚定义：PE2, AF5 */
#define STM32H7XX_SPI4_SCK_PIN1   {LL_GPIO_PIN_2, GPIOE,LL_GPIO_AF_5,LL_AHB4_GRP1_PERIPH_GPIOE}

/* SPI 完整数据宏 */

/** @brief SPI1 完整配置数据（外设、时钟、最大速率 21MHz） */
#define STM32H7XX_SPI1_DATA       {SPI1, LL_APB2_GRP1_PERIPH_SPI1, LL_APB2_GRP1_EnableClock, NULL, NULL, NULL, 21000000}
/** @brief SPI3 完整配置数据（外设、时钟、最大速率 21MHz） */
#define STM32H7XX_SPI3_DATA       {SPI3, LL_APB1_GRP1_PERIPH_SPI3, LL_APB1_GRP1_EnableClock, NULL, NULL, NULL, 21000000}
/** @brief SPI4 完整配置数据（外设、时钟、最大速率 21MHz） */
#define STM32H7XX_SPI4_DATA       {SPI4, LL_APB2_GRP1_PERIPH_SPI4, LL_APB2_GRP2_EnableClock, NULL, NULL, NULL, 21000000}

/**
 * @brief 硬件 SPI 适配器数据结构
 *
 * 包含 SPI 外设基址、时钟信息、MOSI/MISO/SCK 引脚配置和最大速率。
 */
struct stm32h7xx_spi_adapter_s{
	SPI_TypeDef*             	SPIx;           /**< SPI 外设基址 */
    uint32_t                    clock;          /**< 外设时钟使能掩码 */
	void                        (*enable_clock)(uint32_t Periphs); /**< 时钟使能函数指针 */
	struct stm32h7xx_gpio_s     *mosi;          /**< MOSI 引脚配置指针 */
	struct stm32h7xx_gpio_s     *miso;          /**< MISO 引脚配置指针 */
	struct stm32h7xx_gpio_s     *sck;           /**< SCK 引脚配置指针 */
	uint32_t                    max_speed;      /**< 最大支持速率 (Hz) */
};

/* 函数声明 */

/**
 * @brief 注册硬件 SPI 适配器到 LiteOS SPI 框架
 * @param bus_id        SPI 总线 ID
 * @param adapter       SPI 适配器结构体指针
 * @param adapter_data  硬件 SPI 私有数据指针
 * @return 成功返回 0，失败返回负值错误码
 */
int32_t stm32h7xx_spi_register(int32_t bus_id,struct lt_spi_adapter_s *adapter,struct stm32h7xx_spi_adapter_s *adapter_data);

#endif /* _DRV_SPI_STM32H7XX_H_ */
