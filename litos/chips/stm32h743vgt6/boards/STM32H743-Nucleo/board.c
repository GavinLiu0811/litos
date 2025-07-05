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

/* 错误处理函数 */
void Error_Handler(void)
{
    while(1)
    {
        /* 错误处理 */
    }
}

/* 系统时钟配置 */
void SystemClock_Config(void)
{
    /* 使能HSE */
    rcc_osc_on(RCC_HSE);
    rcc_wait_for_osc_ready(RCC_HSE);

    /* 配置PLL */
    rcc_set_main_pll(RCC_PLLSRC_HSE, 25, 336, 2, 7);
    rcc_osc_on(RCC_PLL);
    rcc_wait_for_osc_ready(RCC_PLL);

    /* 配置系统时钟 */
    rcc_set_sysclk_source(RCC_CFGR_SW_PLL);
    rcc_wait_for_sysclk_status(RCC_PLL);

    /* 配置AHB、APB1、APB2分频 */
    rcc_set_hpre(RCC_CFGR_HPRE_DIV_NONE);
    rcc_set_ppre1(RCC_CFGR_PPRE_DIV_4);
    rcc_set_ppre2(RCC_CFGR_PPRE_DIV_2);

    /* 更新系统时钟频率 */
    SystemCoreClockUpdate();
}

/* CPU初始化 */
void cpu_initialize(void)
{
    /* 配置NVIC优先级分组 */
    nvic_set_priority_grouping(0);

    /* 使能系统配置和电源管理时钟 */
    rcc_periph_clock_enable(RCC_SYSCFG);
    rcc_periph_clock_enable(RCC_PWR);

    /* 配置系统时钟 */
    SystemClock_Config();
}

/* I2C1引脚配置 */
struct stm32h7xx_gpio_s stm32h7xx_i2c1_scl = {
    .port = GPIOB,
    .pin = GPIO8,
    .mode = GPIO_MODE_AF,
    .pull_up_down = GPIO_PUPD_NONE,
    .af = GPIO_AF4
};

struct stm32h7xx_gpio_s stm32h7xx_i2c1_sda = {
    .port = GPIOB,
    .pin = GPIO9,
    .mode = GPIO_MODE_AF,
    .pull_up_down = GPIO_PUPD_NONE,
    .af = GPIO_AF4
};

struct stm32h7xx_i2c_adapter stm32h7xx_i2c1;
struct lt_i2c_adapter_s stm32h7xx_i2c_bus1;

/* SPI1引脚配置 */
struct stm32h7xx_gpio_s stm32h7xx_spi1_miso = {
    .port = GPIOA,
    .pin = GPIO6,
    .mode = GPIO_MODE_AF,
    .pull_up_down = GPIO_PUPD_NONE,
    .af = GPIO_AF5
};

struct stm32h7xx_gpio_s stm32h7xx_spi1_mosi = {
    .port = GPIOA,
    .pin = GPIO7,
    .mode = GPIO_MODE_AF,
    .pull_up_down = GPIO_PUPD_NONE,
    .af = GPIO_AF5
};

struct stm32h7xx_gpio_s stm32h7xx_spi1_sck = {
    .port = GPIOA,
    .pin = GPIO5,
    .mode = GPIO_MODE_AF,
    .pull_up_down = GPIO_PUPD_NONE,
    .af = GPIO_AF5
};

/* SPI1 CS引脚配置 */
void stm32h7_spi1_cs_init(void)
{
    /* 使能GPIO时钟 */
    rcc_periph_clock_enable(RCC_GPIOA);
    rcc_periph_clock_enable(RCC_GPIOB);

    /* 配置CS引脚 */
    gpio_mode_setup(GPIOA, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, GPIO4);
    gpio_mode_setup(GPIOB, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, GPIO0);

    /* 设置CS引脚为高电平 */
    gpio_set(GPIOA, GPIO4);
    gpio_set(GPIOB, GPIO0);
}

void stm32h7_spi1_cs_take(int id)
{
    if (id == 1) {
        gpio_clear(GPIOA, GPIO4);
    } else if (id == 2) {
        gpio_clear(GPIOB, GPIO0);
    }
}

void stm32h7_spi1_cs_release(int id)
{
    if (id == 1) {
        gpio_set(GPIOA, GPIO4);
    } else if (id == 2) {
        gpio_set(GPIOB, GPIO0);
    }
}

struct stm32h7xx_spi_adapter_s stm32h7xx_spi1;
struct lt_spi_adapter_s stm32h7xx_spi_bus1;

/* 串口配置 */
struct stm32h7xx_gpio_s stm32h7xx_uart1_txd = {
    .port = GPIOA,
    .pin = GPIO9,
    .mode = GPIO_MODE_AF,
    .pull_up_down = GPIO_PUPD_NONE,
    .af = GPIO_AF7
};

struct stm32h7xx_gpio_s stm32h7xx_uart1_rxd = {
    .port = GPIOA,
    .pin = GPIO10,
    .mode = GPIO_MODE_AF,
    .pull_up_down = GPIO_PUPD_NONE,
    .af = GPIO_AF7
};

struct stm32h7xx_uart_data_s stm32h7xx_uart1_data = {
    .uart = USART1,
    .rcc = RCC_USART1,
    .irq = NVIC_USART1_IRQ,
    .irq_pre_pri = 1,
    .irq_sub_pri = 1
};

struct lt_serial_s stm32h7xx_serial1;

/* 板级初始化 */
void board_initialize(void)
{
    /* CPU初始化 */
    cpu_initialize();

    /* 初始化串口 */
    stm32h7xx_uart1_data.txd = &stm32h7xx_uart1_txd;
    stm32h7xx_uart1_data.rxd = &stm32h7xx_uart1_rxd;
    stm32h7_serial_register(SHELL_DEVICE, &stm32h7xx_serial1, &stm32h7xx_uart1_data,
                           LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | O_RDWR);

    /* 初始化SPI */
    stm32h7xx_spi1.mosi = &stm32h7xx_spi1_mosi;
    stm32h7xx_spi1.miso = &stm32h7xx_spi1_miso;
    stm32h7xx_spi1.sck = &stm32h7xx_spi1_sck;
    stm32h7xx_spi_register(0, &stm32h7xx_spi_bus1, &stm32h7xx_spi1);
    spi_adapter_attach_cs(&stm32h7xx_spi_bus1, stm32h7_spi1_cs_init,
                         stm32h7_spi1_cs_take, stm32h7_spi1_cs_release);

    /* 初始化I2C */
    stm32h7xx_i2c1.scl = &stm32h7xx_i2c1_scl;
    stm32h7xx_i2c1.sda = &stm32h7xx_i2c1_sda;
    stm32h7xx_i2c1.delay_num = 5;
    stm32h7xx_i2c_register(0, &stm32h7xx_i2c_bus1, &stm32h7xx_i2c1);
} 