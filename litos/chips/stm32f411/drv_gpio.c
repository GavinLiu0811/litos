#include "device.h"
#include "device_types.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"


static int32_t stm32f4xx_gpio_init(struct lt_dev_s *dev)
{
    LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);

    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;

    GPIO_InitStruct.Pin = LL_GPIO_PIN_0 | LL_GPIO_PIN_1;
    LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_0 | LL_GPIO_PIN_1);
  
	return 0;
}

static int32_t stm32f4xx_gpio_open(struct lt_dev_s *dev,uint16_t flag)
{
	return 0;
}

static int32_t stm32f4xx_gpio_write(struct lt_dev_s *dev, const void *buffer, int32_t buflen,int32_t pos)
{
	uint32_t *status = (uint32_t *)buffer;


    if(*status & 0x01){
        LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_0);
    }else{
        LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_0);
    }
	
    if(*status & 0x02){
        LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_1);
    }else{
        LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_1);
    }

	return buflen;
}


struct lt_dev_s stm32f4xx_gpio_dev;

int32_t stm32f4xx_gpio_register(void)
{
	stm32f4xx_gpio_dev.init  = stm32f4xx_gpio_init;
	stm32f4xx_gpio_dev.open  = stm32f4xx_gpio_open;
	stm32f4xx_gpio_dev.write = stm32f4xx_gpio_write;
	
	lt_dev_register(&stm32f4xx_gpio_dev,"led",O_WRONLY);
	return 0;
}
