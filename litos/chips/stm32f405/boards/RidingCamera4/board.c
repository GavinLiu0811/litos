/**
 * @file    board.c
 * @brief   RidingCamera4 板级初始化实现 (STM32F405)
 * @author  litos 团队
 * @date    2024
 *
 * @par ChangeLog:
 * - 初始版本：实现系统时钟配置（HSI+PLL 168MHz）、虚拟串口、I2C/串口初始化
 *
 * @note 骑行相机 V4 飞控板的硬件初始化实现。
 *       使用 HSI 内部时钟源，系统主频 168MHz。
 *       包含双 PILink 链路、闪光灯控制、电源管理和相机 GPIO 控制。
 */

#include "stm32f4xx_ll_rcc.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_system.h"
#include "stm32f4xx_ll_utils.h"
#include "stm32f4xx_ll_pwr.h"
#include "stm32f4xx.h"

#include "board.h"

#include "drv_spi.h"
#include "drv_serial.h"
#include "drv_i2c.h"

#ifndef NVIC_PRIORITYGROUP_0
/** @brief NVIC 优先级分组 0：0 位抢占优先级，4 位子优先级 */
#define NVIC_PRIORITYGROUP_0         ((uint32_t)0x00000007)
/** @brief NVIC 优先级分组 1：1 位抢占优先级，3 位子优先级 */
#define NVIC_PRIORITYGROUP_1         ((uint32_t)0x00000006)
/** @brief NVIC 优先级分组 2：2 位抢占优先级，2 位子优先级 */
#define NVIC_PRIORITYGROUP_2         ((uint32_t)0x00000005)
/** @brief NVIC 优先级分组 3：3 位抢占优先级，1 位子优先级 */
#define NVIC_PRIORITYGROUP_3         ((uint32_t)0x00000004)
/** @brief NVIC 优先级分组 4：4 位抢占优先级，0 位子优先级 */
#define NVIC_PRIORITYGROUP_4         ((uint32_t)0x00000003)
#endif

/**
 * @brief  错误处理函数
 * @details 当系统检测到错误状态时调用，默认实现为空。
 * @retval None
 */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
}

/**
 * @brief  系统时钟配置
 * @details 配置 STM32F405 系统时钟：
 *          - HSI 作为 PLL 时钟源
 *          - PLL 倍频至 168MHz (HSI 8MHz / 8 * 168 / 2 = 168MHz)
 * @retval None
 */
void SystemClock_Config(void)
{
  LL_FLASH_SetLatency(LL_FLASH_LATENCY_5);
  while(LL_FLASH_GetLatency()!= LL_FLASH_LATENCY_5)
  {
  }
  LL_PWR_SetRegulVoltageScaling(LL_PWR_REGU_VOLTAGE_SCALE1);
  LL_RCC_HSI_SetCalibTrimming(16);
  LL_RCC_HSI_Enable();

   /* 等待 HSI 就绪 */
  while(LL_RCC_HSI_IsReady() != 1)
  {

  }
  LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_HSI, LL_RCC_PLLM_DIV_8, 168, LL_RCC_PLLP_DIV_2);
  LL_RCC_PLL_Enable();

   /* 等待 PLL 就绪 */
  while(LL_RCC_PLL_IsReady() != 1)
  {

  }
  LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
  LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_4);
  LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_2);
  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL);

   /* 等待系统时钟切换完成 */
  while(LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL)
  {

  }
  LL_Init1msTick(168000000);
  LL_SetSystemCoreClock(168000000);
}

/**
 * @brief  板级复位
 * @details 通过调用 NVIC 系统复位触发 MCU 软复位。
 * @retval None（不返回）
 */
void board_reboot(void)
{
  NVIC_SystemReset();
}

/**
 * @brief  CPU 初始化
 * @details 设置 NVIC 优先级分组为 Group 4，使能 SYSCFG 和 PWR 时钟，配置系统时钟。
 * @retval None
 */
void cpu_initialize(void)
{
    NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);

    LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);

    SystemClock_Config();
}

/*============================ 虚拟串口配置 ============================*/

#include "ptty.h"

/** @brief 虚拟串口设备1 (ttyP1) */
struct ptty_device_s ptty1;
/** @brief 虚拟串口设备2 (ttyP2)，与 ttyP1 配对 */
struct ptty_device_s ptty2;

/*============================ I2C 引脚定义 ============================*/

/** @brief I2C1 SCL 引脚配置 */
struct stm32f4xx_gpio_s       stm32f4xx_i2c1_scl = STM32F4XX_I2C2_SCL_PIN1;
/** @brief I2C1 SDA 引脚配置 */
struct stm32f4xx_gpio_s       stm32f4xx_i2c1_sda = STM32F4XX_I2C2_SDA_PIN1;

/** @brief I2C1 适配器实例 */
struct stm32f4xx_i2c_adapter  stm32f4xx_i2c1;
/** @brief I2C1 抽象总线实例 */
struct lt_i2c_adapter_s       stm32f4xx_i2c_bus1;

/** @brief I2C2 SCL 引脚配置 */
struct stm32f4xx_gpio_s       stm32f4xx_i2c2_scl = STM32F4XX_I2C1_SCL_PIN1;
/** @brief I2C2 SDA 引脚配置 */
struct stm32f4xx_gpio_s       stm32f4xx_i2c2_sda = STM32F4XX_I2C1_SDA_PIN1;

/** @brief I2C2 适配器实例 */
struct stm32f4xx_i2c_adapter  stm32f4xx_i2c2;
/** @brief I2C2 抽象总线实例 */
struct lt_i2c_adapter_s       stm32f4xx_i2c_bus2;

/*============================ 串口配置 ============================*/

/*--------- USART1 (ttyS1 - PILink2) ---------*/

/** @brief USART1 TXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart1_txd  = STM32F4XX_UART1_TXD_PIN1;
/** @brief USART1 RXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart1_rxd  = STM32F4XX_UART1_RXD_PIN1;
/** @brief USART1 通讯数据配置 */
struct stm32f4xx_uart_data_s stm32f4xx_uart1_data = STM32F4XX_UART1_DATA;
/** @brief USART1 串口抽象实例 */
struct lt_serial_s           stm32f4xx_serial1;

/** @brief USART1 TX DMA 通道 */
struct stm32f4xx_dma_data_s  stm32f4xx_uart1_dma_tx = STM32F4XX_UART1_TX_DMA27;
/** @brief USART1 RX DMA 通道 */
struct stm32f4xx_dma_data_s  stm32f4xx_uart1_dma_rx = STM32F4XX_UART1_RX_DMA22;

/*--------- USART2 (ttyS2) ---------*/

/** @brief USART2 TXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart2_txd  = STM32F4XX_UART2_TXD_PIN2;
/** @brief USART2 RXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart2_rxd  = STM32F4XX_UART2_RXD_PIN2;
/** @brief USART2 通讯数据配置 */
struct stm32f4xx_uart_data_s stm32f4xx_uart2_data = STM32F4XX_UART2_DATA;
/** @brief USART2 串口抽象实例 */
struct lt_serial_s           stm32f4xx_serial2;

/*--------- UART4 (ttyS4 - GPS) ---------*/

/** @brief UART4 TXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart4_txd  = STM32F4XX_UART4_TXD_PIN2;
/** @brief UART4 RXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart4_rxd  = STM32F4XX_UART4_RXD_PIN2;
/** @brief UART4 通讯数据配置 */
struct stm32f4xx_uart_data_s stm32f4xx_uart4_data = STM32F4XX_UART4_DATA;
/** @brief UART4 串口抽象实例 */
struct lt_serial_s           stm32f4xx_serial4;

/*--------- USART6 (ttyS6 - PILink) ---------*/

/** @brief USART6 TXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart6_txd  = STM32F4XX_UART6_TXD_PIN2;
/** @brief USART6 RXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart6_rxd  = STM32F4XX_UART6_RXD_PIN2;
/** @brief USART6 通讯数据配置 */
struct stm32f4xx_uart_data_s stm32f4xx_uart6_data = STM32F4XX_UART6_DATA;
/** @brief USART6 串口抽象实例 */
struct lt_serial_s           stm32f4xx_serial6;

/** @brief USART6 TX DMA 通道 */
struct stm32f4xx_dma_data_s  stm32f4xx_uart6_dma_tx = STM32F4XX_UART6_TX_DMA26;
/** @brief USART6 RX DMA 通道 */
struct stm32f4xx_dma_data_s  stm32f4xx_uart6_dma_rx = STM32F4XX_UART6_RX_DMA21;

/*============================ 外设注册函数声明 ============================*/

int32_t  stm32f4xx_pwm_register(void);
int32_t  flash_dev_register(void);
int32_t  stm32f4xx_rgbled_register(void);
int      stm32f4xx_gpio_register(void);
int      stm32f4xx_trigger_register(void);
int32_t  lm75bd_register(void);
int32_t  veml6040_register(void);
int32_t  at24c512_register(void);

/**
 * @brief  板级初始化入口
 * @details 完成 RidingCamera4 硬件初始化：
 *          - 初始化 LiteOS 设备框架、SPI、I2C 总线
 *          - 注册虚拟串口配对 ttyP1/ttyP2
 *          - 注册物理串口（ttyS1/ttyS2/ttyS4/ttyS6）
 *          - 注册 I2C1/I2C2 总线
 *          - 注册板载外设：Flash、RGB LED、GPIO、触发、温度/光传感器、EEPROM
 * @retval None
 */
void board_initialize(void)
{
    lt_dev_init();
    spi_init();
    i2c_init();

    /* 注册虚拟串口配对 */
    ptty_register(&ptty1, "ttyP1", &ptty2, "ttyP2");

    /* 注册 USART1 - PILink 备用链路 */
    stm32f4xx_uart1_data.txd = &stm32f4xx_uart1_txd;
    stm32f4xx_uart1_data.rxd = &stm32f4xx_uart1_rxd;
    stm32f4xx_uart1_data.dma_tx = &stm32f4xx_uart1_dma_tx;
    stm32f4xx_uart1_data.dma_rx = &stm32f4xx_uart1_dma_rx;
    stm32f4_serial_register("ttyS1", &stm32f4xx_serial1, &stm32f4xx_uart1_data, LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | LT_DEVICE_FLAG_DMA_TX | LT_DEVICE_FLAG_DMA_RX | O_RDWR);

    /* 注册 USART2 */
    stm32f4xx_uart2_data.txd = &stm32f4xx_uart2_txd;
    stm32f4xx_uart2_data.rxd = &stm32f4xx_uart2_rxd;
    stm32f4_serial_register("ttyS2", &stm32f4xx_serial2, &stm32f4xx_uart2_data, LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | O_RDWR);

    /* 注册 UART4 - GPS */
    stm32f4xx_uart4_data.txd = &stm32f4xx_uart4_txd;
    stm32f4xx_uart4_data.rxd = &stm32f4xx_uart4_rxd;
    stm32f4_serial_register("ttyS4", &stm32f4xx_serial4, &stm32f4xx_uart4_data, LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | O_RDWR);

    /* 注册 USART6 - PILink 主链路 */
    stm32f4xx_uart6_data.txd    = &stm32f4xx_uart6_txd;
    stm32f4xx_uart6_data.rxd    = &stm32f4xx_uart6_rxd;
    stm32f4xx_uart6_data.dma_tx = &stm32f4xx_uart6_dma_tx;
    stm32f4xx_uart6_data.dma_rx = &stm32f4xx_uart6_dma_rx;
    stm32f4_serial_register("ttyS6", &stm32f4xx_serial6, &stm32f4xx_uart6_data, LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | LT_DEVICE_FLAG_DMA_TX | LT_DEVICE_FLAG_DMA_RX | O_RDWR);

    /* 注册 I2C1 总线 */
    stm32f4xx_i2c1.scl        = &stm32f4xx_i2c1_scl;
    stm32f4xx_i2c1.sda        = &stm32f4xx_i2c1_sda;
    stm32f4xx_i2c1.delay_num  = 5;
    stm32f4xx_i2c_register(0,&stm32f4xx_i2c_bus1, &stm32f4xx_i2c1);

    /* 注册 I2C2 总线 */
    stm32f4xx_i2c2.scl        = &stm32f4xx_i2c2_scl;
    stm32f4xx_i2c2.sda        = &stm32f4xx_i2c2_sda;
    stm32f4xx_i2c2.delay_num  = 5;
    stm32f4xx_i2c_register(1,&stm32f4xx_i2c_bus2, &stm32f4xx_i2c2);

    /* 注册板载外设 */
    flash_dev_register();
    stm32f4xx_rgbled_register();
    stm32f4xx_gpio_register();
    stm32f4xx_trigger_register();
    lm75bd_register();
    veml6040_register();
    at24c512_register();
}
