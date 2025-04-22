#include "device.h"
#include "device_types.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"

struct rgb_color_s rgb_current_color;

static int stm32f4xx_rgbled_init(struct hal_dev_s *dev)
{
	return 0;
}

static int stm32f4xx_rgbled_open(struct hal_dev_s *dev,uint16_t flag)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Mode       = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Speed      = LL_GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.Pull       = LL_GPIO_PULL_NO;

    GPIO_InitStruct.Pin = LL_GPIO_PIN_0 | LL_GPIO_PIN_1 | LL_GPIO_PIN_2;
    LL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_13 | LL_GPIO_PIN_14 | LL_GPIO_PIN_15 );

	return 0;
}

static int32_t  stm32f4xx_rgbled_read(struct hal_dev_s *dev, void *buffer, int size,int pos)
{
    struct rgb_color_s *color = buffer;

    if(size == sizeof(struct rgb_color_s)){
        *color = rgb_current_color;
        return size;
    }

	return -1;
}

static int32_t  stm32f4xx_rgbled_write(struct hal_dev_s *dev, void *buffer, int size,int pos)
{
    struct rgb_color_s *color = buffer;

    if(size == sizeof(struct rgb_color_s)){
        rgb_current_color = *color;

        if(rgb_current_color.red > 127){
            LL_GPIO_ResetOutputPin(GPIOC,LL_GPIO_PIN_0);
        }else{
            LL_GPIO_SetOutputPin(GPIOC,LL_GPIO_PIN_0);
        }

        if(rgb_current_color.green > 127){
            LL_GPIO_ResetOutputPin(GPIOC,LL_GPIO_PIN_1);
        }else{
            LL_GPIO_SetOutputPin(GPIOC,LL_GPIO_PIN_1);
        }

        if(rgb_current_color.blue > 127){
            LL_GPIO_ResetOutputPin(GPIOC,LL_GPIO_PIN_2);
        }else{
            LL_GPIO_SetOutputPin(GPIOC,LL_GPIO_PIN_2);
        }

        return size;
    }

	return -1;
}

struct lt_dev_s stm32f4xx_rgbled_dev;

int stm32f4xx_rgbled_register(void)
{
	stm32f4xx_rgbled_dev.init  = stm32f4xx_rgbled_init;
    stm32f4xx_rgbled_dev.open  = stm32f4xx_rgbled_open;
	stm32f4xx_rgbled_dev.read  = stm32f4xx_rgbled_read;
	stm32f4xx_rgbled_dev.write = stm32f4xx_rgbled_write;
	
	lt_dev_register(&stm32f4xx_rgbled_dev,"rgbled",O_RDWR);
	return 0;
}

