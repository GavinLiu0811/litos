#include "drv_pwm.h"
#include <libopencm3/stm32/timer.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>

#define PWM_PERIOD_NUM   20000

/* PWM初始化 */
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

/* PWM打开 */
static int32_t pwm_open(struct lt_dev_s *dev, uint16_t oflag)
{
    struct lt_pwm_s *pwm = (struct lt_pwm_s *)dev;
    struct stm32h7xx_pwm_data_s *pwm_data = pwm->pwm_data;

    /* 使能定时器输出 */
    timer_enable_break_main_output(pwm_data->timer);
    timer_enable_counter(pwm_data->timer);

    return 0;
}

/* PWM关闭 */
static int32_t pwm_close(struct lt_dev_s *dev)
{
    struct lt_pwm_s *pwm = (struct lt_pwm_s *)dev;
    struct stm32h7xx_pwm_data_s *pwm_data = pwm->pwm_data;

    /* 禁用定时器输出 */
    timer_disable_break_main_output(pwm_data->timer);
    timer_disable_counter(pwm_data->timer);

    return 0;
}

/* PWM写入 */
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

/* PWM控制 */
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

/* 注册PWM设备 */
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