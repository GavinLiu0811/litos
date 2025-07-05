#ifndef _DRV_SPI_STM32H743V_LL_H_
#define _DRV_SPI_STM32H743V_LL_H_

#include "stm32h7xx_ll_spi.h"
#include "stm32h7xx_ll_gpio.h"
#include "stm32h7xx_ll_bus.h"
#include "stm32h7xx_ll_rcc.h"
#include "spi.h"

/* SPI 引脚定义结构 */
typedef struct {
    GPIO_TypeDef *port;
    uint32_t      pin;
    uint32_t      af;
} stm32h7xx_gpio_s;

/* SPI1 引脚定义 */
#define STM32H7XX_SPI1_MISO_PIN1  { GPIOA, LL_GPIO_PIN_6, LL_GPIO_AF_5 }
#define STM32H7XX_SPI1_MOSI_PIN1  { GPIOA, LL_GPIO_PIN_7, LL_GPIO_AF_5 }
#define STM32H7XX_SPI1_SCK_PIN1   { GPIOA, LL_GPIO_PIN_5, LL_GPIO_AF_5 }

/* SPI2 引脚定义 */
#define STM32H7XX_SPI2_MISO_PIN1  { GPIOB, LL_GPIO_PIN_14, LL_GPIO_AF_5 }
#define STM32H7XX_SPI2_MOSI_PIN1  { GPIOB, LL_GPIO_PIN_15, LL_GPIO_AF_5 }
#define STM32H7XX_SPI2_SCK_PIN1   { GPIOB, LL_GPIO_PIN_13, LL_GPIO_AF_5 }

/* SPI 适配结构 */
typedef struct {
    SPI_TypeDef   *spi;
    uint32_t       spi_clk_enable;
    stm32h7xx_gpio_s *mosi;
    stm32h7xx_gpio_s *miso;
    stm32h7xx_gpio_s *sck;

    uint32_t mode;
    uint32_t baudrate;
    uint32_t databits;
    uint32_t cpol;
    uint32_t cpha;
    uint32_t nss;
} stm32h7xx_spi_adapter_s;

/* SPI 初始化宏数据（SPI1） */
#define STM32H7XX_SPI1_DATA { \
    .spi = SPI1, \
    .spi_clk_enable = LL_APB2_GRP1_PERIPH_SPI1, \
    .mode = LL_SPI_MODE_MASTER, \
    .baudrate = LL_SPI_BAUDRATEPRESCALER_DIV8, \
    .databits = LL_SPI_DATAWIDTH_8BIT, \
    .cpol = LL_SPI_POLARITY_LOW, \
    .cpha = LL_SPI_PHASE_1EDGE, \
    .nss = LL_SPI_NSS_SOFT \
}

/* SPI 初始化宏数据（SPI2） */
#define STM32H7XX_SPI2_DATA { \
    .spi = SPI2, \
    .spi_clk_enable = LL_APB1_GRP1_PERIPH_SPI2, \
    .mode = LL_SPI_MODE_MASTER, \
    .baudrate = LL_SPI_BAUDRATEPRESCALER_DIV8, \
    .databits = LL_SPI_DATAWIDTH_8BIT, \
    .cpol = LL_SPI_POLARITY_LOW, \
    .cpha = LL_SPI_PHASE_1EDGE, \
    .nss = LL_SPI_NSS_SOFT \
}

/* 注册函数声明 */
void stm32h7xx_spi_register(int index, struct lt_spi_adapter_s *spi_bus, stm32h7xx_spi_adapter_s *spi);

#endif
