/**
 * @file    drv_soft_spi.h
 * @brief   STM32H743VGT6 软件模拟 SPI 驱动头文件
 * @author  LitOS Team
 * @date    2024
 *
 * @details 使用 GPIO 位操作软件模拟 SPI 时序，适用于低速设备通信。
 *          支持任意 GPIO 引脚，无需硬件 SPI 外设支持。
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

/** @brief SPI1 完整配置数据 */
#define STM32H7XX_SPI1_DATA       {SPI1, LL_APB2_GRP1_PERIPH_SPI1, LL_APB2_GRP1_EnableClock, NULL, NULL, NULL, 21000000}
/** @brief SPI3 完整配置数据 */
#define STM32H7XX_SPI3_DATA       {SPI3, LL_APB1_GRP1_PERIPH_SPI3, LL_APB1_GRP1_EnableClock, NULL, NULL, NULL, 21000000}
/** @brief SPI4 完整配置数据 */
#define STM32H7XX_SPI4_DATA       {SPI4, LL_APB2_GRP1_PERIPH_SPI4, LL_APB1_GRP2_EnableClock, NULL, NULL, NULL, 21000000}

/**
 * @brief 软件模拟 SPI 适配器数据结构
 *
 * 包含 MOSI/MISO/SCK 三个引脚的 GPIO 配置，以及最大速度和延时参数。
 */
struct stm32h7xx_soft_spi_adapter_s{
	struct stm32h7xx_gpio_s     *mosi;      /**< MOSI 引脚配置指针 */
	struct stm32h7xx_gpio_s     *miso;      /**< MISO 引脚配置指针 */
	struct stm32h7xx_gpio_s     *sck;       /**< SCK 引脚配置指针 */
	uint32_t                    max_speed;  /**< 最大支持速率 (Hz) */
	uint32_t                    delay;      /**< 软件延时循环次数（控制时钟频率） */
};

/* 函数声明 */

/**
 * @brief 注册软件模拟 SPI 适配器
 * @param bus_id        SPI 总线 ID
 * @param adapter       SPI 适配器结构体指针
 * @param adapter_data  软件 SPI 私有数据指针
 * @return 成功返回 0，失败返回负值错误码
 */
int32_t stm32h7xx_soft_spi_register(int32_t bus_id,struct lt_spi_adapter_s *adapter,struct stm32h7xx_soft_spi_adapter_s *adapter_data);

#endif /* _DRV_SPI_STM32H7XX_H_ */
