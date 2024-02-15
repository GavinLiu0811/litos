#ifndef _DRV_GPIO_STM32F4XX_H_
#define _DRV_GPIO_STM32F4XX_H_

#include "stm32f4xx_ll_gpio.h"

struct stm32f4xx_gpio_s{
	uint32_t      pin;
	GPIO_TypeDef* port;
	uint32_t      alternate;
	uint32_t      clock;
};


int32_t stm32f4xx_gpio_register(void);

#endif
