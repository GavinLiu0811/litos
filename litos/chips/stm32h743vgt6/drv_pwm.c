/**
 * @file    drv_pwm.c
 * @brief   STM32H743VGT6 PWM 驱动实现
 * @author  LitOS Team
 * @date    2024
 *
 * @details 使用 libopencm3 库实现 STM32H7 定时器 PWM 输出驱动。
 *          支持 4 个通道的 PWM 输出，提供初始化和运行时配置功能。
 *          默认 PWM 周期为 20000（对应 50Hz 刷新率，适用于舵机/电机控制）。
 *
 * ChangeLog:
 * - 2024: 初始版本
 */

#include "drv_pwm.h"
#include <libopencm3/stm32/timer.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>

/** @brief PWM 周期计数值（20000，配合预分频即可得 50Hz） */
#define PWM_PERIOD_NUM   20000

/**
 * @brief PWM 初始化
 * @param dev PWM 设备结构体指针
 * @return 成功返回 0
 *
 * @details 配置定时器时钟和 GPIO 引脚复用功能，设置定时器为向上计数
 *          边缘对齐模式，配置所有 PWM 通道为 PWM1 模式，初始占空比为 0。
 */
static int32_t pwm_init(struct lt_dev_s *dev)
{
    struct lt_pwm_s *pwm = (struct lt_pwm_s *)dev;
    struct stm32h7xx_pwm_data_s *pwm_data = pwm->pwm_data;
    int i;

    /* 使能定时器时钟 */
    rcc_periph_clock_enable(pwm_data->rcc);

    /* 配置所有GPIO引脚 */
    for (i = 0; i < 4; i++) {
        if (pwm_data->pins[i]) {
            gpio_mode_setup(pwm_data->pins[i]->port, pwm_data->pins[i]->mode, 
                          pwm_data->pins[i]->pull_up_down, pwm_data->pins[i]->pin);
            gpio_set_af(pwm_data->pins[i]->port, pwm_data->pins[i]->af, pwm_data->pins[i]->pin);
        }
    }

    /* 配置定时器 */
    timer_set_mode(pwm_data->timer, TIM_CR1_CKD_CK_INT, TIM_CR1_CMS_EDGE, TIM_CR1_DIR_UP);
    timer_set_prescaler(pwm_data->timer, pwm_data->prescaler);
    timer_set_period(pwm_data->timer, PWM_PERIOD_NUM);

    /* 配置所有PWM通道 */
    for (i = 0; i < 4; i++) {
        if (pwm_data->pins[i]) {
            timer_set_oc_mode(pwm_data->timer, pwm_data->channels[i], TIM_OCM_PWM1);
            timer_set_oc_value(pwm_data->timer, pwm_data->channels[i], 0);
            timer_enable_oc_output(pwm_data->timer, pwm_data->channels[i]);
            timer_enable_oc_preload(pwm_data->timer, pwm_data->channels[i]);
        }
    }

    /* 使能定时器 */
    timer_enable_counter(pwm_data->timer);

    return 0;
}

/**
 * @brief PWM 打开
 * @param dev   PWM 设备结构体指针
 * @param oflag 打开标志
 * @return 成功返回 0
 *
 * @details 使能定时器主输出（Break 功能）和计数器，开始输出 PWM 波形。
 */
static int32_t pwm_open(struct lt_dev_s *dev, uint16_t oflag)
{
    struct lt_pwm_s *pwm = (struct lt_pwm_s *)dev;
    struct stm32h7xx_pwm_data_s *pwm_data = pwm->pwm_data;

    /* 使能定时器输出 */
    timer_enable_break_main_output(pwm_data->timer);
    timer_enable_counter(pwm_data->timer);

    return 0;
}

/**
 * @brief PWM 关闭
 * @param dev PWM 设备结构体指针
 * @return 成功返回 0
 *
 * @details 禁用定时器主输出（Break 功能）和计数器，停止 PWM 输出。
 */
static int32_t pwm_close(struct lt_dev_s *dev)
{
    struct lt_pwm_s *pwm = (struct lt_pwm_s *)dev;
    struct stm32h7xx_pwm_data_s *pwm_data = pwm->pwm_data;

    /* 禁用定时器输出 */
    timer_disable_break_main_output(pwm_data->timer);
    timer_disable_counter(pwm_data->timer);

    return 0;
}

/**
 * @brief PWM 写入（设置各通道占空比）
 * @param dev    PWM 设备结构体指针
 * @param buffer 占空比数组指针 (uint8_t[4]，每个通道 0~100%)
 * @param size   数据大小，必须为 4 字节
 * @param pos    写入位置
 * @return 成功返回写入字节数（4），失败返回 -1
 *
 * @details buffer 指向的 4 字节分别对应 4 个通道的占空比百分比 (0~100)。
 *          内部转换为比较值写入定时器 CCR。
 */
static int32_t pwm_write(struct lt_dev_s *dev, const void *buffer, int32_t size, int32_t pos)
{
    struct lt_pwm_s *pwm = (struct lt_pwm_s *)dev;
    struct stm32h7xx_pwm_data_s *pwm_data = pwm->pwm_data;
    uint8_t *duty = (uint8_t *)buffer;
    uint32_t compare;
    int i;

    if (size != 4) {  /* 需要4个字节的数据，每个通道一个 */
        return -1;
    }

    /* 设置所有通道的占空比 */
    for (i = 0; i < 4; i++) {
        if (pwm_data->pins[i]) {
            compare = (PWM_PERIOD_NUM * duty[i]) / 100;
            timer_set_oc_value(pwm_data->timer, pwm_data->channels[i], compare);
        }
    }

    return size;
}

/**
 * @brief PWM 控制（配置周期和预分频）
 * @param dev  PWM 设备结构体指针
 * @param cmd  控制命令
 * @param args 配置参数指针 (struct stm32h7xx_pwm_data_s *)
 * @return 成功返回 0，失败返回 -1
 *
 * @details 支持的命令:
 *          - LT_DEVICE_CTRL_CONFIG: 设置 PWM 周期 (period) 和预分频器 (prescaler)
 */
static int32_t pwm_ioctl(struct lt_dev_s *dev, uint32_t cmd, void *args)
{
    struct lt_pwm_s *pwm = (struct lt_pwm_s *)dev;
    struct stm32h7xx_pwm_data_s *pwm_data = pwm->pwm_data;

    switch (cmd) {
        case LT_DEVICE_CTRL_CONFIG:
            if (args) {
                struct stm32h7xx_pwm_data_s *cfg = (struct stm32h7xx_pwm_data_s *)args;
                if (cfg->period > 0) {
                    pwm_data->period = cfg->period;
                    timer_set_period(pwm_data->timer, pwm_data->period);
                }
                if (cfg->prescaler > 0) {
                    pwm_data->prescaler = cfg->prescaler;
                    timer_set_prescaler(pwm_data->timer, pwm_data->prescaler);
                }
            }
            break;

        default:
            return -1;
    }

    return 0;
}

/**
 * @brief 注册 PWM 设备到 LiteOS 设备框架
 * @param name     设备名称字符串
 * @param pwm      PWM 设备结构体指针
 * @param pwm_data PWM 私有数据指针
 * @param flag     设备打开标志
 */
void stm32h7xx_pwm_register(char *name, struct lt_pwm_s *pwm, struct stm32h7xx_pwm_data_s *pwm_data, uint16_t flag)
{
    pwm->dev.init = pwm_init;
    pwm->dev.open = pwm_open;
    pwm->dev.close = pwm_close;
    pwm->dev.write = pwm_write;
    pwm->dev.ioctl = pwm_ioctl;
    pwm->pwm_data = pwm_data;

    lt_dev_register(&pwm->dev, name, flag);
}
