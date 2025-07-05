#include "device.h"
#include "drv_gpio.h"
#include "device_types.h"

#include "stm32h7xx_ll_bus.h"
#include "stm32h7xx_ll_gpio.h"
#include "stm32h7xx_ll_rcc.h"

#define STM32_GPIO_PORT_NUM 6
#define STM32_GPIO_PIN_NUM 16

uint32_t gpio_pin_list[STM32_GPIO_PIN_NUM] = {
    LL_GPIO_PIN_0, LL_GPIO_PIN_1, LL_GPIO_PIN_2, LL_GPIO_PIN_3,
    LL_GPIO_PIN_4, LL_GPIO_PIN_5, LL_GPIO_PIN_6, LL_GPIO_PIN_7,
    LL_GPIO_PIN_8, LL_GPIO_PIN_9, LL_GPIO_PIN_10, LL_GPIO_PIN_11,
    LL_GPIO_PIN_12, LL_GPIO_PIN_13, LL_GPIO_PIN_14, LL_GPIO_PIN_15
};

GPIO_TypeDef* gpio_port_list[STM32_GPIO_PORT_NUM] = {
    GPIOA, GPIOB, GPIOC, GPIOD, GPIOE, GPIOF
};

uint32_t gpio_clock_list[STM32_GPIO_PORT_NUM] = {
    LL_AHB4_GRP1_PERIPH_GPIOA,
    LL_AHB4_GRP1_PERIPH_GPIOB,
    LL_AHB4_GRP1_PERIPH_GPIOC,
    LL_AHB4_GRP1_PERIPH_GPIOD,
    LL_AHB4_GRP1_PERIPH_GPIOE,
    LL_AHB4_GRP1_PERIPH_GPIOF
};

static int32_t stm32h7_gpio_init(struct lt_dev_s *dev) {
    return 0;
}

static int32_t stm32h7_gpio_open(struct lt_dev_s *dev, uint16_t flag) {
    return 0;
}

static int32_t stm32h7_gpio_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos) {
    return 0;
}

static int32_t stm32h7_gpio_write(struct lt_dev_s *dev, const void *buffer, int32_t size, int32_t pos) {
    struct gpio_info_s *info = (struct gpio_info_s *)buffer;
    unsigned int port_index = info->port & 0x0F;
    unsigned int pin_index  = info->pin & 0xFF;

    if (port_index < STM32_GPIO_PORT_NUM && pin_index < STM32_GPIO_PIN_NUM) {
        if (info->status) {
            LL_GPIO_SetOutputPin(gpio_port_list[port_index], gpio_pin_list[pin_index]);
        } else {
            LL_GPIO_ResetOutputPin(gpio_port_list[port_index], gpio_pin_list[pin_index]);
        }
        return 0;
    }

    return -1;
}

static int32_t stm32h7_gpio_ioctl(struct lt_dev_s *dev, uint32_t cmd, void *args) {
    struct gpio_info_s *info = (struct gpio_info_s *)args;
    unsigned int port_index = info->port & 0x0F;
    unsigned int pin_index  = info->pin & 0xFF;

    if (cmd == LT_DEVICE_CTRL_CONFIG) {
        if (port_index < STM32_GPIO_PORT_NUM && pin_index < STM32_GPIO_PIN_NUM) {
            LL_GPIO_InitTypeDef gpio_init = {0};

            LL_AHB4_GRP1_EnableClock(gpio_clock_list[port_index]);

            gpio_init.Pin        = gpio_pin_list[pin_index];
            gpio_init.Mode       = (info->mode == LT_GPIO_MODE_OUTPUT) ? LL_GPIO_MODE_OUTPUT :
                                   (info->mode == LT_GPIO_MODE_AF)     ? LL_GPIO_MODE_ALTERNATE :
                                   (info->mode == LT_GPIO_MODE_ANALOG) ? LL_GPIO_MODE_ANALOG :
                                                                      LL_GPIO_MODE_INPUT;
            gpio_init.OutputType = (info->otype == LT_GPIO_OTYPE_OD) ? LL_GPIO_OUTPUT_OPENDRAIN : LL_GPIO_OUTPUT_PUSHPULL;
            gpio_init.Pull       = (info->pull == LT_GPIO_PULLUP)    ? LL_GPIO_PULL_UP :
                                   (info->pull == LT_GPIO_PULLDOWN)  ? LL_GPIO_PULL_DOWN :
                                                                    LL_GPIO_PULL_NO;

            gpio_init.Speed      = (info->speed == LT_GPIO_SPEED_LOW)      ? LL_GPIO_SPEED_FREQ_LOW :
                                   (info->speed == LT_GPIO_SPEED_MEDIUM)   ? LL_GPIO_SPEED_FREQ_MEDIUM :
                                   (info->speed == LT_GPIO_SPEED_VERYHIGH) ? LL_GPIO_SPEED_FREQ_VERY_HIGH :
                                                                         LL_GPIO_SPEED_FREQ_HIGH;

            if (info->mode == LT_GPIO_MODE_AF) {
                LL_GPIO_SetAFPin_0_7(gpio_port_list[port_index], gpio_pin_list[pin_index], info->alternate);
            }

            LL_GPIO_Init(gpio_port_list[port_index], &gpio_init);

            if (info->mode == LT_GPIO_MODE_OUTPUT) {
                if (info->status)
                    LL_GPIO_SetOutputPin(gpio_port_list[port_index], gpio_pin_list[pin_index]);
                else
                    LL_GPIO_ResetOutputPin(gpio_port_list[port_index], gpio_pin_list[pin_index]);
            }

            return 0;
        }
    }

    return -1;
}

struct lt_dev_s stm32h7_gpio_dev;

int stm32h7_gpio_register(void) {
    stm32h7_gpio_dev.init  = stm32h7_gpio_init;
    stm32h7_gpio_dev.open  = stm32h7_gpio_open;
    stm32h7_gpio_dev.read  = stm32h7_gpio_read;
    stm32h7_gpio_dev.write = stm32h7_gpio_write;
    stm32h7_gpio_dev.ioctl = stm32h7_gpio_ioctl;

    lt_dev_register(&stm32h7_gpio_dev, "gpio", O_RDWR);
    return 0;
}
