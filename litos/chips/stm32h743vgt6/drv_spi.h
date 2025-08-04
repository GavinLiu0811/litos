#ifndef _DRV_SPI_STM32H7XX_H_
#define _DRV_SPI_STM32H7XX_H_

#include "stm32h7xx_ll_gpio.h"
#include "spi.h"
#include "drv_gpio.h"

#define STM32H7XX_SPI1_MOSI_PIN1  {LL_GPIO_PIN_5, GPIOA,LL_GPIO_AF_5,LL_AHB4_GRP1_PERIPH_GPIOA}
#define STM32H7XX_SPI1_MISO_PIN1  {LL_GPIO_PIN_6, GPIOA,LL_GPIO_AF_5,LL_AHB4_GRP1_PERIPH_GPIOA}
#define STM32H7XX_SPI1_SCK_PIN1   {LL_GPIO_PIN_7, GPIOA,LL_GPIO_AF_5,LL_AHB4_GRP1_PERIPH_GPIOA}

#define STM32H7XX_SPI3_MOSI_PIN1  {LL_GPIO_PIN_12, GPIOC,LL_GPIO_AF_6,LL_AHB4_GRP1_PERIPH_GPIOC}
#define STM32H7XX_SPI3_MISO_PIN1  {LL_GPIO_PIN_11, GPIOC,LL_GPIO_AF_6,LL_AHB4_GRP1_PERIPH_GPIOC}
#define STM32H7XX_SPI3_SCK_PIN1   {LL_GPIO_PIN_10, GPIOC,LL_GPIO_AF_6,LL_AHB4_GRP1_PERIPH_GPIOC}

#define STM32H7XX_SPI4_MOSI_PIN1  {LL_GPIO_PIN_6, GPIOE,LL_GPIO_AF_5,LL_AHB4_GRP1_PERIPH_GPIOE}
#define STM32H7XX_SPI4_MISO_PIN1  {LL_GPIO_PIN_5, GPIOE,LL_GPIO_AF_5,LL_AHB4_GRP1_PERIPH_GPIOE}
#define STM32H7XX_SPI4_SCK_PIN1   {LL_GPIO_PIN_2, GPIOE,LL_GPIO_AF_5,LL_AHB4_GRP1_PERIPH_GPIOE}


#define STM32H7XX_SPI1_DATA       {SPI1, LL_APB2_GRP1_PERIPH_SPI1, LL_APB2_GRP1_EnableClock, NULL, NULL, NULL, 21000000}
#define STM32H7XX_SPI3_DATA       {SPI3, LL_APB1_GRP1_PERIPH_SPI3, LL_APB1_GRP1_EnableClock, NULL, NULL, NULL, 21000000}
#define STM32H7XX_SPI4_DATA       {SPI4, LL_APB2_GRP1_PERIPH_SPI4, LL_APB1_GRP2_EnableClock, NULL, NULL, NULL, 21000000}

struct stm32h7xx_spi_adapter_s{
	SPI_TypeDef*             	SPIx;
    uint32_t                    clock;
	void                        (*enable_clock)(uint32_t Periphs);
	struct stm32h7xx_gpio_s     *mosi;
	struct stm32h7xx_gpio_s     *miso;
	struct stm32h7xx_gpio_s     *sck;
	uint32_t                    max_speed;
};

int32_t stm32h7xx_spi_register(int32_t bus_id,struct lt_spi_adapter_s *adapter,struct stm32h7xx_spi_adapter_s *adapter_data);

#endif
