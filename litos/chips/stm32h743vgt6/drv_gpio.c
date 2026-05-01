/**
 * @file    drv_gpio.c
 * @brief   STM32H743VGT6 GPIO 驱动实现
 * @author  LitOS Team
 * @date    2024
 *
 * @details 实现 LiteOS 设备框架下的 GPIO 驱动。
 *          支持 GPIO 输出控制、模式配置（输入/输出/复用/模拟）、
 *          上下拉配置、输出类型和速度配置。
 *          使用 STM32H7 LL 库操作寄存器。
 *
 * ChangeLog:
 * - 2024: 初始版本
 */

#include "device.h"
#include "drv_gpio.h"

#include "stm32h7xx_ll_bus.h"
#include "stm32h7xx_ll_gpio.h"
#include "stm32h7xx_ll_rcc.h"

/** @brief STM32H743VGT6 GPIO 端口数量（GPIOA ~ GPIOF） */
#define STM32_GPIO_PORT_NUM 6

/** @brief 每个 GPIO 端口的引脚数量（0~15） */
#define STM32_GPIO_PIN_NUM 16

/**
 * @brief GPIO 引脚号查找表
 *
 * 将引脚索引 (0~15) 映射为 LL 库的引脚掩码 (LL_GPIO_PIN_0 ~ LL_GPIO_PIN_15)。
 */
uint32_t gpio_pin_list[STM32_GPIO_PIN_NUM] = {
    LL_GPIO_PIN_0, LL_GPIO_PIN_1, LL_GPIO_PIN_2, LL_GPIO_PIN_3,
    LL_GPIO_PIN_4, LL_GPIO_PIN_5, LL_GPIO_PIN_6, LL_GPIO_PIN_7,
    LL_GPIO_PIN_8, LL_GPIO_PIN_9, LL_GPIO_PIN_10, LL_GPIO_PIN_11,
    LL_GPIO_PIN_12, LL_GPIO_PIN_13, LL_GPIO_PIN_14, LL_GPIO_PIN_15
};

/**
 * @brief GPIO 端口基址查找表（索引 0~5 对应 GPIOA ~ GPIOF）
 */
GPIO_TypeDef* gpio_port_list[STM32_GPIO_PORT_NUM] = {
    GPIOA, GPIOB, GPIOC, GPIOD, GPIOE, GPIOF
};

/**
 * @brief GPIO 端口时钟使能掩码查找表
 */
uint32_t gpio_clock_list[STM32_GPIO_PORT_NUM] = {
    LL_AHB4_GRP1_PERIPH_GPIOA,
    LL_AHB4_GRP1_PERIPH_GPIOB,
    LL_AHB4_GRP1_PERIPH_GPIOC,
    LL_AHB4_GRP1_PERIPH_GPIOD,
    LL_AHB4_GRP1_PERIPH_GPIOE,
    LL_AHB4_GRP1_PERIPH_GPIOF
};

/**
 * @brief GPIO 设备初始化回调
 * @param dev GPIO 设备结构体指针
 * @return 成功返回 0
 */
static int32_t stm32h7_gpio_init(struct lt_dev_s *dev) {
    return 0;
}

/**
 * @brief GPIO 设备打开回调
 * @param dev  GPIO 设备结构体指针
 * @param flag 打开标志
 * @return 成功返回 0
 */
static int32_t stm32h7_gpio_open(struct lt_dev_s *dev, uint16_t flag) {
    return 0;
}

/**
 * @brief GPIO 设备读取回调（保留接口，当前未实现）
 * @param dev    设备结构体指针
 * @param buffer 读取缓冲区
 * @param size   读取大小
 * @param pos    读取位置
 * @return 成功返回 0
 */
static int32_t stm32h7_gpio_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos) {
    return 0;
}

/**
 * @brief GPIO 设备写入回调（设置引脚输出电平）
 * @param dev    设备结构体指针
 * @param buffer GPIO 信息结构体指针 (struct gpio_info_s *)
 * @param size   数据大小
 * @param pos    写入位置
 * @return 成功返回 0，失败返回 -1
 */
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

/**
 * @brief GPIO 设备控制回调（配置引脚模式）
 * @param dev  设备结构体指针
 * @param cmd  控制命令
 * @param args GPIO 信息结构体指针 (struct gpio_info_s *)
 * @return 成功返回 0，失败返回 -1
 *
 * @details 支持的命令:
 *          - LT_DEVICE_CTRL_CONFIG: 配置 GPIO 引脚的工作模式、输出类型、
 *            上下拉、速度和复用功能
 */
static int32_t stm32h7_gpio_ioctl(struct lt_dev_s *dev, uint32_t cmd, void *args) {
    struct gpio_info_s *info = (struct gpio_info_s *)args;
    unsigned int port_index = info->port & 0x0F;
    unsigned int pin_index  = info->pin & 0xFF;

    if (cmd == LT_DEVICE_CTRL_CONFIG) {
        if (port_index < STM32_GPIO_PORT_NUM && pin_index < STM32_GPIO_PIN_NUM) {
            LL_GPIO_InitTypeDef gpio_init = {0};

            /* 使能 GPIO 端口时钟 */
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

            /* 复用模式下设置复用功能号 */
            if (info->mode == LT_GPIO_MODE_AF) {
                LL_GPIO_SetAFPin_0_7(gpio_port_list[port_index], gpio_pin_list[pin_index], info->alternate);
            }

            LL_GPIO_Init(gpio_port_list[port_index], &gpio_init);

            /* 输出模式下设置初始电平 */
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

/** @brief STM32H7 GPIO 设备实例 */
struct lt_dev_s stm32h7_gpio_dev;

/**
 * @brief 注册 GPIO 设备到 LiteOS 设备框架
 * @return 成功返回 0
 */
int stm32h7_gpio_register(void) {
    stm32h7_gpio_dev.init  = stm32h7_gpio_init;
    stm32h7_gpio_dev.open  = stm32h7_gpio_open;
    stm32h7_gpio_dev.read  = stm32h7_gpio_read;
    stm32h7_gpio_dev.write = stm32h7_gpio_write;
    stm32h7_gpio_dev.ioctl = stm32h7_gpio_ioctl;

    lt_dev_register(&stm32h7_gpio_dev, "gpio", O_RDWR);
    return 0;
}
