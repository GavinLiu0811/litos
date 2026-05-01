/**
 * @file    drv_pwm.h
 * @brief   STM32H743VGT6 PWM 驱动头文件
 * @author  LitOS Team
 * @date    2024
 *
 * @details 使用 libopencm3 库实现 STM32H7 定时器 PWM 输出功能。
 *          支持最多 4 个通道的 PWM 输出配置，提供 TIM8 引脚预定义宏。
 *          包含定时器/GPIO 结构体定义和注册函数声明。
 */

#ifndef _DRV_PWM_STM32H743V_H_
#define _DRV_PWM_STM32H743V_H_

#include "device.h"
#include <libopencm3/stm32/timer.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>

/* 定时器相关宏定义 */

/** @brief 时钟分频系数：CK_INT（不分频） */
#define TIM_CR1_CKD_CK_INT    0x0000

/** @brief 边缘对齐模式（中心对齐禁用） */
#define TIM_CR1_CMS_EDGE      0x0000

/** @brief 向上计数方向 */
#define TIM_CR1_DIR_UP        0x0000

/** @brief PWM 模式 1：CNT < CCR 时输出有效电平 */
#define TIM_OCM_PWM1          0x0006

/**
 * @brief STM32H7 GPIO 引脚结构体（libopencm3 适配）
 *
 * 包含引脚的端口、引脚号、模式、上下拉和复用功能。
 */
struct stm32h7xx_gpio_s {
    uint32_t port;          /**< GPIO 端口 */
    uint32_t pin;           /**< GPIO 引脚号 */
    uint32_t mode;          /**< GPIO 模式（如 GPIO_MODE_AF） */
    uint32_t pull_up_down;  /**< 上下拉配置 */
    uint32_t af;            /**< 复用功能号（如 GPIO_AF3） */
};

/**
 * @brief PWM 外设数据结构
 *
 * 包含定时器、时钟、4个通道的引脚配置和通道号、周期、预分频值。
 */
struct stm32h7xx_pwm_data_s {
    uint32_t timer;                      /**< 定时器外设基址（如 TIM8） */
    uint32_t rcc;                        /**< 定时器 RCC 时钟使能 */
    struct stm32h7xx_gpio_s *pins[4];    /**< 4 个通道的引脚配置指针数组 */
    uint32_t channels[4];                /**< 4 个通道的通道号（TIM_OC1~OC4） */
    uint32_t period;                     /**< PWM 周期（ARR 值） */
    uint32_t prescaler;                  /**< 定时器预分频值 */
};

/* PWM 引脚预定义宏 */

/** @brief TIM8 通道 1 引脚定义：PC6, AF3 */
#define STM32H7XX_TIM8_CH1_PIN1 { \
    .port = GPIOC, \
    .pin = GPIO6, \
    .mode = GPIO_MODE_AF, \
    .pull_up_down = GPIO_PUPD_NONE, \
    .af = GPIO_AF3 \
}

/** @brief TIM8 通道 2 引脚定义：PC7, AF3 */
#define STM32H7XX_TIM8_CH2_PIN1 { \
    .port = GPIOC, \
    .pin = GPIO7, \
    .mode = GPIO_MODE_AF, \
    .pull_up_down = GPIO_PUPD_NONE, \
    .af = GPIO_AF3 \
}

/** @brief TIM8 通道 3 引脚定义：PC8, AF3 */
#define STM32H7XX_TIM8_CH3_PIN1 { \
    .port = GPIOC, \
    .pin = GPIO8, \
    .mode = GPIO_MODE_AF, \
    .pull_up_down = GPIO_PUPD_NONE, \
    .af = GPIO_AF3 \
}

/** @brief TIM8 通道 4 引脚定义：PC9, AF3 */
#define STM32H7XX_TIM8_CH4_PIN1 { \
    .port = GPIOC, \
    .pin = GPIO9, \
    .mode = GPIO_MODE_AF, \
    .pull_up_down = GPIO_PUPD_NONE, \
    .af = GPIO_AF3 \
}

/** @brief TIM8 PWM 完整数据定义（4通道、周期20000、预分频168） */
#define STM32H7XX_TIM8_DATA { \
    .timer = TIM8, \
    .rcc = RCC_TIM8, \
    .pins = {&STM32H7XX_TIM8_CH1_PIN1, &STM32H7XX_TIM8_CH2_PIN1, \
             &STM32H7XX_TIM8_CH3_PIN1, &STM32H7XX_TIM8_CH4_PIN1}, \
    .channels = {TIM_OC1, TIM_OC2, TIM_OC3, TIM_OC4}, \
    .period = 20000, \
    .prescaler = 168 \
}

/**
 * @brief PWM 设备结构体
 *
 * 封装了 LiteOS 设备结构和 PWM 私有数据。
 */
struct lt_pwm_s {
    struct lt_dev_s dev;                 /**< LiteOS 设备基结构体 */
    struct stm32h7xx_pwm_data_s *pwm_data; /**< PWM 私有数据指针 */
};

/* 函数声明 */

/**
 * @brief 注册 PWM 设备到 LiteOS 设备框架
 * @param name    设备名称字符串
 * @param pwm     PWM 设备结构体指针
 * @param pwm_data PWM 私有数据指针
 * @param flag    设备打开标志
 */
void stm32h7xx_pwm_register(char *name, struct lt_pwm_s *pwm, struct stm32h7xx_pwm_data_s *pwm_data, uint16_t flag);

#endif /* _DRV_PWM_STM32H743V_H_ */
