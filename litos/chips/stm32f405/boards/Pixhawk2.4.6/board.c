/**
 * @file    board.c
 * @brief   Pixhawk 2.4.6 板级初始化实现 (STM32F405)
 * @author  litos 团队
 * @date    2024
 *
 * @par ChangeLog:
 * - 初始版本：实现系统时钟配置（HSE+PLL 168MHz）、外设映射、SPI/I2C/串口初始化
 *
 * @note 兼容 Pixhawk 2.4.6 硬件标准的板级初始化实现。
 *       使用 HSE 外部晶振，系统主频 168MHz，定时器时钟 2 倍频。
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
 * @details 初始化 4 个 SPI 片选引脚为推挽输出，默认置高：
 *          - PC2, PC13, PC15, PD7
 * @retval None
 */
void stm32f4_spi1_cs_init(void)
{
    LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOC);
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOD);

    GPIO_InitStruct.Pin = LL_GPIO_PIN_2 | LL_GPIO_PIN_13 | LL_GPIO_PIN_15;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    LL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = LL_GPIO_PIN_7;
    LL_GPIO_Init(GPIOD, &GPIO_InitStruct);

    LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_2);
    LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_13);
    LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_15);
    LL_GPIO_SetOutputPin(GPIOD, LL_GPIO_PIN_7);
}

/**
 * @brief  SPI1 片选选中
 * @details 根据从设备 ID 拉低对应片选引脚：
 *          id=1 → PC2, id=2 → PC13, id=3 → PC15, id=4 → PD7
 * @param[in] id 从设备 ID (1~4)
 * @retval None
 */
void stm32f4_spi1_cs_take(int id)
{
    if(id == 1){
        LL_GPIO_ResetOutputPin(GPIOC, LL_GPIO_PIN_2);
    }

    if(id == 2){
        LL_GPIO_ResetOutputPin(GPIOC, LL_GPIO_PIN_13);
    }

    if(id == 3){
        LL_GPIO_ResetOutputPin(GPIOC, LL_GPIO_PIN_15);
    }

    if(id == 4){
        LL_GPIO_ResetOutputPin(GPIOD, LL_GPIO_PIN_7);
    }
}

/**
 * @brief  SPI1 片选释放
 * @details 根据从设备 ID 拉高对应片选引脚：
 *          id=1 → PC2, id=2 → PC13, id=3 → PC15, id=4 → PD7
 * @param[in] id 从设备 ID (1~4)
 * @retval None
 */
void stm32f4_spi1_cs_release(int id)
{
    if(id == 1){
        LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_2);
    }

    if(id == 2){
        LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_13);
    }

    if(id == 3){
        LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_15);
    }

    if(id == 4){
        LL_GPIO_SetOutputPin(GPIOD, LL_GPIO_PIN_7);
    }
}

/** @brief SPI1 适配器数据 */
struct stm32f4xx_spi_adapter_s stm32f4xx_spi1 = STM32F4XX_SPI1_DATA;
/** @brief SPI1 抽象总线实例 */
struct lt_spi_adapter_s stm32f4xx_spi_bus1;

/*============================ 串口配置 ============================*/

/*--------- USART2 (ttyS1 - MAVLink) ---------*/

/** @brief USART2 TXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart2_txd  = STM32F4XX_UART2_TXD_PIN1;
/** @brief USART2 RXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart2_rxd  = STM32F4XX_UART2_RXD_PIN1;
/** @brief USART2 通讯数据配置 */
struct stm32f4xx_uart_data_s stm32f4xx_uart2_data = STM32F4XX_UART2_DATA;
/** @brief USART2 串口抽象实例 */
struct lt_serial_s           stm32f4xx_serial2;

/*--------- UART4 (ttyS2 - SBUS) ---------*/

/** @brief UART4 TXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart4_txd  = STM32F4XX_UART4_TXD_PIN1;
/** @brief UART4 RXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart4_rxd  = STM32F4XX_UART4_RXD_PIN1;
/** @brief UART4 通讯数据配置 */
struct stm32f4xx_uart_data_s stm32f4xx_uart4_data = STM32F4XX_UART4_DATA;
/** @brief UART4 串口抽象实例 */
struct lt_serial_s           stm32f4xx_serial4;

/*--------- UART7 (ttyS5 - Shell) ---------*/

/** @brief UART7 TX DMA 通道 */
struct stm32f4xx_dma_data_s  stm32f4xx_uart7_dma_tx = STM32F4XX_UART7_TX_DMA15;
/** @brief UART7 RX DMA 通道 */
struct stm32f4xx_dma_data_s  stm32f4xx_uart7_dma_rx = STM32F4XX_UART7_RX_DMA13;

/** @brief UART7 TXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart7_txd  = STM32F4XX_UART7_TXD_PIN1;
/** @brief UART7 RXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart7_rxd  = STM32F4XX_UART7_RXD_PIN1;
/** @brief UART7 通讯数据配置 */
struct stm32f4xx_uart_data_s stm32f4xx_uart7_data = STM32F4XX_UART7_DATA;
/** @brief UART7 串口抽象实例 */
struct lt_serial_s           stm32f4xx_serial7;

/*--------- UART8 (ttyS4 - GPS) ---------*/

/** @brief UART8 TX DMA 通道 */
struct stm32f4xx_dma_data_s  stm32f4xx_uart8_dma_tx = STM32F4XX_UART8_TX_DMA10;
/** @brief UART8 RX DMA 通道 */
struct stm32f4xx_dma_data_s  stm32f4xx_uart8_dma_rx = STM32F4XX_UART8_RX_DMA16;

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
void lsm303d_register(void);
int ist8310_register(void);

/**
 * @brief  板级初始化入口
 * @details 完成 Pixhawk 2.4.6 硬件初始化流程：
 *          - 调用 cpu_initialize() 配置系统时钟
 *          - 注册串口设备（ttyS1/ttyS2/ttyS4/ttyS5）
 *          - 注册 SPI1 总线及片选回调
 *          - 注册 I2C1/I2C2 总线
 *          - 注册 MPU6000、LSM303D、IST8310 传感器
 * @retval None
 */
void board_initialize(void)
{
    cpu_initialize();

    /* 注册 USART2 - MAVLink（设备名 ttyS1） */
    stm32f4xx_uart2_data.txd = &stm32f4xx_uart2_txd;
    stm32f4xx_uart2_data.rxd = &stm32f4xx_uart2_rxd;
    stm32f4_serial_register("ttyS1",&stm32f4xx_serial2,&stm32f4xx_uart2_data,LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | O_RDWR);

    /* 注册 UART4 - SBUS 接收机（设备名 ttyS2） */
    stm32f4xx_uart4_data.txd = &stm32f4xx_uart4_txd;
    stm32f4xx_uart4_data.rxd = &stm32f4xx_uart4_rxd;
    stm32f4_serial_register("ttyS2",&stm32f4xx_serial4,&stm32f4xx_uart4_data,LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | O_RDWR);

    /* 注册 UART8 - GPS（设备名 ttyS4） */
    stm32f4xx_uart8_data.txd = &stm32f4xx_uart8_txd;
    stm32f4xx_uart8_data.rxd = &stm32f4xx_uart8_rxd;
    stm32f4xx_uart8_data.dma_tx = &stm32f4xx_uart8_dma_tx;
    stm32f4xx_uart8_data.dma_rx = &stm32f4xx_uart8_dma_rx;
    stm32f4_serial_register("ttyS4",&stm32f4xx_serial8,&stm32f4xx_uart8_data,LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | LT_DEVICE_FLAG_DMA_TX | LT_DEVICE_FLAG_DMA_RX | O_RDWR);

    /* 注册 UART7 - Shell 控制台（设备名 ttyS5） */
    stm32f4xx_uart7_data.txd = &stm32f4xx_uart7_txd;
    stm32f4xx_uart7_data.rxd = &stm32f4xx_uart7_rxd;
    stm32f4xx_uart7_data.dma_tx = &stm32f4xx_uart7_dma_tx;
    stm32f4xx_uart7_data.dma_rx = &stm32f4xx_uart7_dma_rx;
    stm32f4_serial_register("ttyS5",&stm32f4xx_serial7,&stm32f4xx_uart7_data,LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | LT_DEVICE_FLAG_DMA_TX | LT_DEVICE_FLAG_DMA_RX | O_RDWR);

    /* 注册 SPI1 总线 */
    stm32f4xx_spi1.mosi       = &stm32f4xx_spi1_mosi,
    stm32f4xx_spi1.miso       = &stm32f4xx_spi1_miso,
    stm32f4xx_spi1.sck        = &stm32f4xx_spi1_sck,
    stm32f4xx_spi_register(0,&stm32f4xx_spi_bus1,&stm32f4xx_spi1);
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

    /* 注册传感器 */
    mpu6000_register();
    lsm303d_register();
    ist8310_register();
}
