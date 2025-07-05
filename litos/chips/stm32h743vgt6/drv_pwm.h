#ifndef _DRV_PWM_STM32H743V_H_
#define _DRV_PWM_STM32H743V_H_

#include "device.h"
#include <libopencm3/stm32/timer.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>

/* 定时器相关宏定义 */
#define TIM_CR1_CKD_CK_INT    0x0000
#define TIM_CR1_CMS_EDGE      0x0000
#define TIM_CR1_DIR_UP        0x0000
#define TIM_OCM_PWM1          0x0006

/* GPIO结构体定义 */
struct stm32h7xx_gpio_s {
    uint32_t port;
    uint32_t pin;
    uint32_t mode;
    uint32_t pull_up_down;
    uint32_t af;
};

/* PWM数据结构 */
struct stm32h7xx_pwm_data_s {
    uint32_t timer;
    uint32_t rcc;
    struct stm32h7xx_gpio_s *pins[4];  /* 支持4个通道的引脚配置 */
    uint32_t channels[4];              /* 4个通道的通道号 */
    uint32_t period;
    uint32_t prescaler;
};

/* PWM引脚定义 */
#define STM32H7XX_TIM8_CH1_PIN1 { \
    .port = GPIOC, \
    .pin = GPIO6, \
    .mode = GPIO_MODE_AF, \
    .pull_up_down = GPIO_PUPD_NONE, \
    .af = GPIO_AF3 \
}

#define STM32H7XX_TIM8_CH2_PIN1 { \
    .port = GPIOC, \
    .pin = GPIO7, \
    .mode = GPIO_MODE_AF, \
    .pull_up_down = GPIO_PUPD_NONE, \
    .af = GPIO_AF3 \
}

#define STM32H7XX_TIM8_CH3_PIN1 { \
    .port = GPIOC, \
    .pin = GPIO8, \
    .mode = GPIO_MODE_AF, \
    .pull_up_down = GPIO_PUPD_NONE, \
    .af = GPIO_AF3 \
}

#define STM32H7XX_TIM8_CH4_PIN1 { \
    .port = GPIOC, \
    .pin = GPIO9, \
    .mode = GPIO_MODE_AF, \
    .pull_up_down = GPIO_PUPD_NONE, \
    .af = GPIO_AF3 \
}

/* PWM数据定义 */
#define STM32H7XX_TIM8_DATA { \
    .timer = TIM8, \
    .rcc = RCC_TIM8, \
    .pins = {&STM32H7XX_TIM8_CH1_PIN1, &STM32H7XX_TIM8_CH2_PIN1, \
             &STM32H7XX_TIM8_CH3_PIN1, &STM32H7XX_TIM8_CH4_PIN1}, \
    .channels = {TIM_OC1, TIM_OC2, TIM_OC3, TIM_OC4}, \
    .period = 20000, \
    .prescaler = 168 \
}

/* PWM设备结构体 */
struct lt_pwm_s {
    struct lt_dev_s dev;
    struct stm32h7xx_pwm_data_s *pwm_data;
};

/* 函数声明 */
void stm32h7xx_pwm_register(char *name, struct lt_pwm_s *pwm, struct stm32h7xx_pwm_data_s *pwm_data, uint16_t flag);

#endif 