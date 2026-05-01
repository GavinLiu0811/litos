/**
 * @file    board.c
 * @brief   InsBoard2 板级初始化实现 (STM32F405)
 * @author  litos 团队
 * @date    2024
 *
 * @par ChangeLog:
 * - 初始版本：实现系统时钟配置（HSE+PLL 168MHz）、外设映射、SPI/I2C/串口初始化
 *
 * @note InsBoard2 惯性导航飞控板的硬件初始化实现。
 *       使用 HSE 外部晶振作为时钟源，系统主频 168MHz。
 */

#include "stm32f4xx_ll_rcc.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_system.h"
#include "stm32f4xx_ll_utils.h"
#include "stm32f4xx_ll_pwr.h"
#include "stm32f4xx.h"

#include "drv_spi_stm32f4xx.h"
#include "drv_serial_stm32f4xx.h"
#include "drv_i2c_stm32f4xx.h"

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
 *          用户可在 USER CODE 区域添加自定义错误处理逻辑。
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
 *          - HSE 外部晶振作为 PLL 时钟源
 *          - PLL 倍频至 168MHz (HSE / 12 * 168 / 2 = 168MHz)
 *          - AHB 不分频，APB1 4 分频，APB2 2 分频
 *          - Flash 等待周期设为 5
 *          - 定时器时钟预分频设为 2 倍
 * @retval None
 */
void SystemClock_Config(void)
{
  LL_FLASH_SetLatency(LL_FLASH_LATENCY_5);
  while(LL_FLASH_GetLatency()!= LL_FLASH_LATENCY_5)
  {
  }
  LL_PWR_SetRegulVoltageScaling(LL_PWR_REGU_VOLTAGE_SCALE1);
  LL_PWR_DisableOverDriveMode();
  LL_RCC_HSE_Enable();

   /* 等待 HSE 就绪 */
  while(LL_RCC_HSE_IsReady() != 1)
  {

  }
  LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_HSE, LL_RCC_PLLM_DIV_12, 168, LL_RCC_PLLP_DIV_2);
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
  LL_SetSystemCoreClock(168000000);
  LL_RCC_SetTIMPrescaler(LL_RCC_TIM_PRESCALER_TWICE);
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

/*============================ I2C1 (总线0) 引脚定义 ============================*/

/** @brief I2C1 SCL 引脚配置 */
struct stm32f4xx_gpio_s       stm32f4xx_i2c1_scl = STM32F4XX_I2C1_SCL_PIN1;
/** @brief I2C1 SDA 引脚配置 */
struct stm32f4xx_gpio_s       stm32f4xx_i2c1_sda = STM32F4XX_I2C1_SDA_PIN1;

/** @brief I2C1 适配器实例 */
struct stm32f4xx_i2c_adapter  stm32f4xx_i2c1;
/** @brief I2C1 抽象总线实例 */
struct lt_i2c_adapter_s       stm32f4xx_i2c_bus1;

/*============================ I2C2 (总线1) 引脚定义 ============================*/

/** @brief I2C2 SCL 引脚配置 */
struct stm32f4xx_gpio_s       stm32f4xx_i2c2_scl = STM32F4XX_I2C2_SCL_PIN1;
/** @brief I2C2 SDA 引脚配置 */
struct stm32f4xx_gpio_s       stm32f4xx_i2c2_sda = STM32F4XX_I2C2_SDA_PIN1;

/** @brief I2C2 适配器实例 */
struct stm32f4xx_i2c_adapter  stm32f4xx_i2c2;
/** @brief I2C2 抽象总线实例 */
struct lt_i2c_adapter_s       stm32f4xx_i2c_bus2;

/*============================ SPI1 引脚定义 ============================*/

/** @brief SPI1 MISO 引脚配置 */
struct stm32f4xx_gpio_s        stm32f4xx_spi1_miso = STM32F4XX_SPI1_MISO_PIN1;
/** @brief SPI1 MOSI 引脚配置 */
struct stm32f4xx_gpio_s        stm32f4xx_spi1_mosi = STM32F4XX_SPI1_MOSI_PIN1;
/** @brief SPI1 SCK 引脚配置 */
struct stm32f4xx_gpio_s        stm32f4xx_spi1_sck  = STM32F4XX_SPI1_SCK_PIN1;

/**
 * @brief  SPI1 片选引脚初始化
 * @details 初始化 6 个 SPI 片选引脚为推挽输出，默认置高：
 *          - PA10, PB0, PB1, PD0, PD1, PD10, PC0
 *          用于 SPI1 总线上多个从设备的独立片选控制。
 * @retval None
 */
void stm32f4_spi1_cs_init(void)
{
    LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOB);
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOC);
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOD);

    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;

    GPIO_InitStruct.Pin = LL_GPIO_PIN_10;
    LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = LL_GPIO_PIN_0 | LL_GPIO_PIN_1;
    LL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = LL_GPIO_PIN_0 | LL_GPIO_PIN_1 | LL_GPIO_PIN_10;
    LL_GPIO_Init(GPIOD, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = LL_GPIO_PIN_0;
    LL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_10);
    LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_0);
    LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_1);

    LL_GPIO_SetOutputPin(GPIOD, LL_GPIO_PIN_0);
    LL_GPIO_SetOutputPin(GPIOD, LL_GPIO_PIN_1);
    LL_GPIO_SetOutputPin(GPIOD, LL_GPIO_PIN_10);

    LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_0);
}

/**
 * @brief  SPI1 片选选中
 * @details 根据从设备 ID 拉低对应片选引脚：
 *          id=1 → PB1, id=2 → PB0, id=3 → PD1,
 *          id=4 → PD10, id=5 → PA10, id=6 → PC0
 * @param[in] id 从设备 ID (1~6)
 * @retval None
 */
void stm32f4_spi1_cs_take(int id)
{
    if(id == 1){
        LL_GPIO_ResetOutputPin(GPIOB, LL_GPIO_PIN_1);
    }

    if(id == 2){
        LL_GPIO_ResetOutputPin(GPIOB, LL_GPIO_PIN_0);
    }

    if(id == 3){
        LL_GPIO_ResetOutputPin(GPIOD, LL_GPIO_PIN_1);
    }

    if(id == 4){
        LL_GPIO_ResetOutputPin(GPIOD, LL_GPIO_PIN_10);
    }

    if(id == 5){
        LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_10);
    }

    if(id == 6){
        LL_GPIO_ResetOutputPin(GPIOC, LL_GPIO_PIN_0);
    }
}

/**
 * @brief  SPI1 片选释放
 * @details 根据从设备 ID 拉高对应片选引脚：
 *          id=1 → PB1, id=2 → PB0, id=3 → PD1,
 *          id=4 → PD10, id=5 → PA10, id=6 → PC0
 * @param[in] id 从设备 ID (1~6)
 * @retval None
 */
void stm32f4_spi1_cs_release(int id)
{
    if(id == 1){
        LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_1);
    }

    if(id == 2){
        LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_0);
    }

    if(id == 3){
        LL_GPIO_SetOutputPin(GPIOD, LL_GPIO_PIN_1);
    }

    if(id == 4){
        LL_GPIO_SetOutputPin(GPIOD, LL_GPIO_PIN_10);
    }

    if(id == 5){
        LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_10);
    }

    if(id == 6){
        LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_0);
    }
}

/** @brief SPI1 适配器数据 */
struct stm32f4xx_spi_adapter_s stm32f4xx_spi1 = STM32F4XX_SPI1_DATA;
/** @brief SPI1 抽象总线实例 */
struct lt_spi_adapter_s stm32f4xx_spi_bus1;

/*============================ 串口配置 ============================*/

/*--------- USART1 (ttyS1 - MAVLink) ---------*/

/** @brief USART1 TXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart1_txd  = STM32F4XX_UART1_TXD_PIN2;
/** @brief USART1 RXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart1_rxd  = STM32F4XX_UART1_RXD_PIN2;
/** @brief USART1 通讯数据配置 */
struct stm32f4xx_uart_data_s stm32f4xx_uart1_data = STM32F4XX_UART1_DATA;
/** @brief USART1 串口抽象实例 */
struct lt_serial_s           stm32f4xx_serial1;

/** @brief USART1 TX DMA 通道 */
struct stm32f4xx_dma_data_s  stm32f4xx_uart1_dma_tx = STM32F4XX_UART1_TX_DMA27;
/** @brief USART1 RX DMA 通道 */
struct stm32f4xx_dma_data_s  stm32f4xx_uart1_dma_rx = STM32F4XX_UART1_RX_DMA22;

/*--------- USART2 (ttyS2 - SBUS) ---------*/

/** @brief USART2 TXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart2_txd  = STM32F4XX_UART2_TXD_PIN1;
/** @brief USART2 RXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart2_rxd  = STM32F4XX_UART2_RXD_PIN1;
/** @brief USART2 通讯数据配置 */
struct stm32f4xx_uart_data_s stm32f4xx_uart2_data = STM32F4XX_UART2_DATA;
/** @brief USART2 串口抽象实例 */
struct lt_serial_s           stm32f4xx_serial2;

/*--------- USART3 (ttyS3 - Shell) ---------*/

/** @brief USART3 TXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart3_txd  = STM32F4XX_UART3_TXD_PIN1;
/** @brief USART3 RXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart3_rxd  = STM32F4XX_UART3_RXD_PIN1;
/** @brief USART3 通讯数据配置 */
struct stm32f4xx_uart_data_s stm32f4xx_uart3_data = STM32F4XX_UART3_DATA;
/** @brief USART3 串口抽象实例 */
struct lt_serial_s           stm32f4xx_serial3;

/** @brief USART3 TX DMA 通道 */
struct stm32f4xx_dma_data_s  stm32f4xx_uart3_dma_tx = STM32F4XX_UART3_TX_DMA13;
/** @brief USART3 RX DMA 通道 */
struct stm32f4xx_dma_data_s  stm32f4xx_uart3_dma_rx = STM32F4XX_UART3_RX_DMA11;

/*--------- UART8 (ttyS8 - GPS) ---------*/

/** @brief UART8 TXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart8_txd  = STM32F4XX_UART8_TXD_PIN1;
/** @brief UART8 RXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart8_rxd  = STM32F4XX_UART8_RXD_PIN1;
/** @brief UART8 通讯数据配置 */
struct stm32f4xx_uart_data_s stm32f4xx_uart8_data = STM32F4XX_UART8_DATA;
/** @brief UART8 串口抽象实例 */
struct lt_serial_s           stm32f4xx_serial8;

/*============================ 外设注册函数声明 ============================*/

int  stm32_spi2_init(void);
int  oled_register(void);
void stm32f4_serial_init(void);
void mpu6000_register(void);
void icm40609d_register(void);
void lsm303d_register(void);
int  ist8310_register(void);
void spl06_spi_register(void);
int  stm32f4xx_pwm_register(void);
int  flash_dev_register(void);

/**
 * @brief  板级初始化入口
 * @details 完成 InsBoard2 硬件初始化流程：
 *          - 调用 cpu_initialize() 配置系统时钟
 *          - 注册各串口设备（ttyS1/ttyS2/ttyS3/ttyS8）
 *          - 注册 SPI1 总线及片选回调
 *          - 注册 I2C1/I2C2 总线
 *          - 注册板载 IMU、气压计、磁力计、PWM 和 Flash 设备
 * @retval None
 */
void board_initialize(void)
{
    cpu_initialize();

    /* 注册 USART1 - MAVLink */
    stm32f4xx_uart1_data.txd = &stm32f4xx_uart1_txd;
    stm32f4xx_uart1_data.rxd = &stm32f4xx_uart1_rxd;
    stm32f4xx_uart1_data.dma_tx = &stm32f4xx_uart1_dma_tx;
    stm32f4xx_uart1_data.dma_rx = &stm32f4xx_uart1_dma_rx;
    stm32f4_serial_register("ttyS1",&stm32f4xx_serial1,&stm32f4xx_uart1_data,LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | LT_DEVICE_FLAG_DMA_TX | LT_DEVICE_FLAG_DMA_RX | O_RDWR);

    /* 注册 USART2 - SBUS 接收机 */
    stm32f4xx_uart2_data.txd = &stm32f4xx_uart2_txd;
    stm32f4xx_uart2_data.rxd = &stm32f4xx_uart2_rxd;
    stm32f4_serial_register("ttyS2",&stm32f4xx_serial2,&stm32f4xx_uart2_data,LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | O_RDWR);

    /* 注册 USART3 - Shell 控制台 */
    stm32f4xx_uart3_data.txd = &stm32f4xx_uart3_txd;
    stm32f4xx_uart3_data.rxd = &stm32f4xx_uart3_rxd;
    stm32f4xx_uart3_data.dma_tx = &stm32f4xx_uart3_dma_tx;
    stm32f4xx_uart3_data.dma_rx = &stm32f4xx_uart3_dma_rx;
    stm32f4_serial_register("ttyS3",&stm32f4xx_serial3,&stm32f4xx_uart3_data,LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | LT_DEVICE_FLAG_DMA_TX | LT_DEVICE_FLAG_DMA_RX | O_RDWR);

    /* 注册 UART8 - GPS */
    stm32f4xx_uart8_data.txd = &stm32f4xx_uart8_txd;
    stm32f4xx_uart8_data.rxd = &stm32f4xx_uart8_rxd;
    stm32f4_serial_register("ttyS8",&stm32f4xx_serial8,&stm32f4xx_uart8_data,LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | O_RDWR);

    /* 注册 SPI1 总线 */
    stm32f4xx_spi1.mosi       = &stm32f4xx_spi1_mosi,
    stm32f4xx_spi1.miso       = &stm32f4xx_spi1_miso,
    stm32f4xx_spi1.sck        = &stm32f4xx_spi1_sck,
    stm32f4xx_spi_register(1,&stm32f4xx_spi_bus1,&stm32f4xx_spi1);
    spi_adapter_attach_cs(&stm32f4xx_spi_bus1,stm32f4_spi1_cs_init,stm32f4_spi1_cs_take,stm32f4_spi1_cs_release);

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

    /* 注册传感器和外设 */
    icm40609d_register();
    spl06_spi_register();
    ist8310_register();
    stm32f4xx_pwm_register();
    flash_dev_register();
}
