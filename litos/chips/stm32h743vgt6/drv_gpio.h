#ifndef _DRV_GPIO_H_
#define _DRV_GPIO_H_

#include "stm32h7xx_ll_gpio.h"
#include "stm32h7xx_ll_bus.h"

// GPIO 配置结构体
typedef struct {
    uint32_t port;        // GPIOA ~ GPIOK
    uint16_t pin;         // LL_GPIO_PIN_x
    uint8_t  mode;        // GPIO_MODE_INPUT, GPIO_MODE_OUTPUT, ...
    uint8_t  pull;        // GPIO_PULLUP, GPIO_PULLDOWN, GPIO_NOPULL
    uint8_t  otype;       // GPIO_OTYPE_PP, GPIO_OTYPE_OD
    uint8_t  speed;       // GPIO_SPEED_LOW, GPIO_SPEED_MEDIUM, ...
    uint8_t  alternate;   // AF0~AF15
    uint8_t  status;      // 输出初始状态
} gpio_info_s;

#endif
