/**
 * @file    board.c
 * @brief   STM32H743-Nucleo 板级初始化实现 (STM32H743VGT6)
 * @author  litos 团队
 * @date    2024
 *
 * @par ChangeLog:
 * - 初始版本：实现系统时钟配置（HSE+PLL 168MHz）、SPI/I2C/串口初始化
 *
 * @note STM32H743 Nucleo 开发板的硬件初始化实现。
 *       使用 libopencm3 库，系统主频 168MHz。
 *       支持 USART1、SPI1、I2C1 等外设。
 */

#include "board.h"
#include "drv_serial.h"
#include "drv_spi.h"
#include "drv_i2c.h"
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/usart.h>
#include <libopencm3/stm32/spi.h>
#include <libopencm3/stm32/i2c.h>
#include <libopencm3/cm3/nvic.h>

/**
 * @brief  错误处理函数
 * @details 当系统检测到不可恢复的错误时进入死循环，
 *          可在此处添加调试输出或看门狗复位逻辑。
 * @retval None（不返回）
 */
void Error_Handler(void)
{
    while(1)
    {
        /* 错误处理 */
    }
}

/**
 * @brief  系统时钟配置
 * @details 配置 STM32H743 系统时钟（使用 libopencm3 API）：
 *          - HSE 外部晶振作为 PLL 时钟源（8MHz）
 *          - PLL 倍频至 168MHz
 *          - AHB 不分频，APB1 4 分频，APB2 2 分频
 * @retval None
 */
void SystemClock_Config(void)
{
    /* 使能 HSE */
    rcc_osc_on(RCC_HSE);
    rcc_wait_for_osc_ready(RCC_HSE);

    /* 配置 PLL */
    rcc_set_main_pll(RCC_PLLSRC_HSE, 25, 336, 2, 7);
    rcc_osc_on(RCC_PLL);
    rcc_wait_for_osc_ready(RCC_PLL);

    /* 配置系统时钟源为 PLL */
    rcc_set_sysclk_source(RCC_CFGR_SW_PLL);
    rcc_wait_for_sysclk_status(RCC_PLL);

    /* 配置 AHB/APB1/APB2 分频 */
    rcc_set_hpre(RCC_CFGR_HPRE_DIV_NONE);
    rcc_set_ppre1(RCC_CFGR_PPRE_DIV_4);
    rcc_set_ppre2(RCC_CFGR_PPRE_DIV_2);

    /* 更新系统时钟频率 */
    SystemCoreClockUpdate();
}

/**
 * @brief  CPU 初始化
 * @details 配置 NVIC 优先级分组，使能 SYSCFG 和 PWR 时钟，
 *          然后配置系统时钟。
 * @retval None
 */
void cpu_initialize(void)
{
    /* 配置 NVIC 优先级分组 */
    nvic_set_priority_grouping(0);

    /* 使能系统配置和电源管理时钟 */
    rcc_periph_clock_enable(RCC_SYSCFG);
    rcc_periph_clock_enable(RCC_PWR);

    /* 配置系统时钟 */
    SystemClock_Config();
}

/*============================ I2C1 引脚定义 ============================*/

/** @brief I2C1 SCL 引脚配置 (PB8, AF4) */
struct stm32h7xx_gpio_s stm32h7xx_i2c1_scl = {
    .port = GPIOB,
    .pin = GPIO8,
    .mode = GPIO_MODE_AF,
    .pull_up_down = GPIO_PUPD_NONE,
    .af = GPIO_AF4
};

/** @brief I2C1 SDA 引脚配置 (PB9, AF4) */
struct stm32h7xx_gpio_s stm32h7xx_i2c1_sda = {
    .port = GPIOB,
    .pin = GPIO9,
    .mode = GPIO_MODE_AF,
    .pull_up_down = GPIO_PUPD_NONE,
    .af = GPIO_AF4
};

/** @brief I2C1 适配器实例 */
struct stm32h7xx_i2c_adapter stm32h7xx_i2c1;
/** @brief I2C1 抽象总线实例 */
struct lt_i2c_adapter_s stm32h7xx_i2c_bus1;

/*============================ SPI1 引脚定义 ============================*/

/** @brief SPI1 MISO 引脚配置 (PA6, AF5) */
struct stm32h7xx_gpio_s stm32h7xx_spi1_miso = {
    .port = GPIOA,
    .pin = GPIO6,
    .mode = GPIO_MODE_AF,
    .pull_up_down = GPIO_PUPD_NONE,
    .af = GPIO_AF5
};

/** @brief SPI1 MOSI 引脚配置 (PA7, AF5) */
struct stm32h7xx_gpio_s stm32h7xx_spi1_mosi = {
    .port = GPIOA,
    .pin = GPIO7,
    .mode = GPIO_MODE_AF,
    .pull_up_down = GPIO_PUPD_NONE,
    .af = GPIO_AF5
};

/** @brief SPI1 SCK 引脚配置 (PA5, AF5) */
struct stm32h7xx_gpio_s stm32h7xx_spi1_sck = {
    .port = GPIOA,
    .pin = GPIO5,
    .mode = GPIO_MODE_AF,
    .pull_up_down = GPIO_PUPD_NONE,
    .af = GPIO_AF5
};

/**
 * @brief  SPI1 片选引脚初始化
 * @details 配置 PA4 和 PB0 为推挽输出，默认置高。
 * @retval None
 */
void stm32h7_spi1_cs_init(void)
{
    /* 使能 GPIO 时钟 */
    rcc_periph_clock_enable(RCC_GPIOA);
    rcc_periph_clock_enable(RCC_GPIOB);

    /* 配置 CS 引脚为推挽输出 */
    gpio_mode_setup(GPIOA, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, GPIO4);
    gpio_mode_setup(GPIOB, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, GPIO0);

    /* CS 引脚默认置高 */
    gpio_set(GPIOA, GPIO4);
    gpio_set(GPIOB, GPIO0);
}

/**
 * @brief  SPI1 片选选中
 * @details id=1 选通 PA4，id=2 选通 PB0。
 * @param[in] id 从设备 ID (1 或 2)
 * @retval None
 */
void stm32h7_spi1_cs_take(int id)
{
    if (id == 1) {
        gpio_clear(GPIOA, GPIO4);
    } else if (id == 2) {
        gpio_clear(GPIOB, GPIO0);
    }
}

/**
 * @brief  SPI1 片选释放
 * @details id=1 释放 PA4，id=2 释放 PB0。
 * @param[in] id 从设备 ID (1 或 2)
 * @retval None
 */
void stm32h7_spi1_cs_release(int id)
{
    if (id == 1) {
        gpio_set(GPIOA, GPIO4);
    } else if (id == 2) {
        gpio_set(GPIOB, GPIO0);
    }
}

/** @brief SPI1 适配器实例 */
struct stm32h7xx_spi_adapter_s stm32h7xx_spi1;
/** @brief SPI1 抽象总线实例 */
struct lt_spi_adapter_s stm32h7xx_spi_bus1;

/*============================ 串口配置 ============================*/

/** @brief USART1 TXD 引脚配置 (PA9, AF7) */
struct stm32h7xx_gpio_s stm32h7xx_uart1_txd = {
    .port = GPIOA,
    .pin = GPIO9,
    .mode = GPIO_MODE_AF,
    .pull_up_down = GPIO_PUPD_NONE,
    .af = GPIO_AF7
};

/** @brief USART1 RXD 引脚配置 (PA10, AF7) */
struct stm32h7xx_gpio_s stm32h7xx_uart1_rxd = {
    .port = GPIOA,
    .pin = GPIO10,
    .mode = GPIO_MODE_AF,
    .pull_up_down = GPIO_PUPD_NONE,
    .af = GPIO_AF7
};

/** @brief USART1 通讯数据配置 */
struct stm32h7xx_uart_data_s stm32h7xx_uart1_data = {
    .uart = USART1,
    .rcc = RCC_USART1,
    .irq = NVIC_USART1_IRQ,
    .irq_pre_pri = 1,
    .irq_sub_pri = 1
};

/** @brief USART1 串口抽象实例 */
struct lt_serial_s stm32h7xx_serial1;

/**
 * @brief  板级初始化入口
 * @details 完成 Nucleo-H743ZI 硬件初始化：
 *          - 调用 cpu_initialize() 配置系统时钟
 *          - 注册 USART1 (ttyS1) 串口设备
 *          - 注册 SPI1 总线及片选回调
 *          - 注册 I2C1 总线
 * @retval None
 */
void board_initialize(void)
{
    /* CPU 初始化 */
    cpu_initialize();

    /* 注册 USART1 - Shell 控制台 */
    stm32h7xx_uart1_data.txd = &stm32h7xx_uart1_txd;
    stm32h7xx_uart1_data.rxd = &stm32h7xx_uart1_rxd;
    stm32h7_serial_register(SHELL_DEVICE, &stm32h7xx_serial1, &stm32h7xx_uart1_data,
                           LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | O_RDWR);

    /* 注册 SPI1 总线 */
    stm32h7xx_spi1.mosi = &stm32h7xx_spi1_mosi;
    stm32h7xx_spi1.miso = &stm32h7xx_spi1_miso;
    stm32h7xx_spi1.sck = &stm32h7xx_spi1_sck;
    stm32h7xx_spi_register(0, &stm32h7xx_spi_bus1, &stm32h7xx_spi1);
    spi_adapter_attach_cs(&stm32h7xx_spi_bus1, stm32h7_spi1_cs_init,
                         stm32h7_spi1_cs_take, stm32h7_spi1_cs_release);

    /* 注册 I2C1 总线 */
    stm32h7xx_i2c1.scl = &stm32h7xx_i2c1_scl;
    stm32h7xx_i2c1.sda = &stm32h7xx_i2c1_sda;
    stm32h7xx_i2c1.delay_num = 5;
    stm32h7xx_i2c_register(0, &stm32h7xx_i2c_bus1, &stm32h7xx_i2c1);
}
