#ifndef _DRV_GPIO_H_
#define _DRV_GPIO_H_

#include "stm32h7xx_ll_gpio.h"
#include "stm32h7xx_ll_bus.h"
#include "device_types.h"

struct stm32h7xx_gpio_s{
	uint32_t      pin;
	GPIO_TypeDef* port;
	uint32_t      alternate;
	uint32_t      clock;
};

#endif
