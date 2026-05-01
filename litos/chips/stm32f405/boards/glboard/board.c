/**
 * @file    board.c
 * @brief   GLBoard 板级初始化实现 (STM32F405)
 * @author  litos 团队
 * @date    2024
 *
 * @par ChangeLog:
 * - 初始版本：实现系统时钟配置、外设映射、SPI/I2C/串口初始化和板级初始化
 *
 * @note 实现 GLBoard 飞控板的硬件初始化，包括时钟、GPIO、通讯外设和传感器注册。
 */

#include "stm32f4xx_ll_rcc.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_system.h"
#include "stm32f4xx_ll_utils.h"
#include "stm32f4xx_ll_pwr.h"
#include "stm32f4xx.h"

#include "drv_spi.h"
#include "drv_serial.h"
#include "drv_i2c.h"

#include "board.h"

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
 *          - HSI 作为 PLL 时钟源
 *          - PLL 倍频至 168MHz (HSI 8MHz / 8 * 168 / 2 = 168MHz)
 *          - AHB 不分频，APB1 4 分频，APB2 2 分频
 *          - Flash 等待周期设为 5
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
 * @brief  CPU 初始化
 * @details 设置 NVIC 优先级分组为 Group 4（4 位抢占优先级，0 位子优先级），
 *          使能 SYSCFG 和 PWR 外设时钟，然后配置系统时钟。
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

/** @brief I2C1 SCL 引脚配置（复用为 I2C2_SCL） */
struct stm32f4xx_gpio_s       stm32f4xx_i2c1_scl = STM32F4XX_I2C2_SCL_PIN1;
/** @brief I2C1 SDA 引脚配置（复用为 I2C2_SDA） */
struct stm32f4xx_gpio_s       stm32f4xx_i2c1_sda = STM32F4XX_I2C2_SDA_PIN1;

/** @brief I2C1 适配器实例 */
struct stm32f4xx_i2c_adapter  stm32f4xx_i2c1;
/** @brief I2C1 抽象总线实例 */
struct lt_i2c_adapter_s       stm32f4xx_i2c_bus1;

/*============================ I2C2 (总线1) 引脚定义 ============================*/

/** @brief I2C2 SCL 引脚配置（复用为 I2C1_SCL） */
struct stm32f4xx_gpio_s       stm32f4xx_i2c2_scl = STM32F4XX_I2C1_SCL_PIN1;
/** @brief I2C2 SDA 引脚配置（复用为 I2C1_SDA） */
struct stm32f4xx_gpio_s       stm32f4xx_i2c2_sda = STM32F4XX_I2C1_SDA_PIN1;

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
 * @details 初始化 GPIOA Pin4 和 GPIOC Pin4 为推挽输出，默认置高。
 *          用于 SPI1 总线上的两个从设备片选控制。
 * @retval None
 */
void stm32f4_spi1_cs_init(void)
{
  LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

  LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
  LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOC);

  GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
  GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;

  GPIO_InitStruct.Pin = LL_GPIO_PIN_4;
  LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = LL_GPIO_PIN_4;
  LL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_4);
  LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_4);
}

/**
 * @brief  SPI1 片选选中
 * @details 通过拉低对应片选引脚来选中 SPI 从设备。
 *          id=1 选通 GPIOC Pin4，id=2 选通 GPIOA Pin4。
 * @param[in] id 从设备 ID（1 或 2）
 * @retval None
 */
void stm32f4_spi1_cs_take(int32_t id)
{
  if(id == 1){
    LL_GPIO_ResetOutputPin(GPIOC, LL_GPIO_PIN_4);
  }

  if(id == 2){
    LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_4);
  }
}

/**
 * @brief  SPI1 片选释放
 * @details 通过拉高对应片选引脚来释放 SPI 从设备。
 *          id=1 释放 GPIOC Pin4，id=2 释放 GPIOA Pin4。
 * @param[in] id 从设备 ID（1 或 2）
 * @retval None
 */
void stm32f4_spi1_cs_release(int32_t id)
{
  if(id == 1){
    LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_4);
  }

  if(id == 2){
    LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_4);
  }
}

/** @brief SPI1 适配器数据 */
struct stm32f4xx_spi_adapter_s stm32f4xx_spi1 = STM32F4XX_SPI1_DATA;
/** @brief SPI1 抽象总线实例 */
struct lt_spi_adapter_s stm32f4xx_spi_bus1;

/*============================ 串口配置 ============================*/

/*--------- USART1 (ttyS1 - Shell) ---------*/

/** @brief USART1 TXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart1_txd  = STM32F4XX_UART1_TXD_PIN1;
/** @brief USART1 RXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart1_rxd  = STM32F4XX_UART1_RXD_PIN1;
/** @brief USART1 通讯数据配置 */
struct stm32f4xx_uart_data_s stm32f4xx_uart1_data = STM32F4XX_UART1_DATA;
/** @brief USART1 串口抽象实例 */
struct lt_serial_s           stm32f4xx_serial1;

/** @brief USART1 TX DMA 通道 (DMA2 Stream7/Ch4) */
struct stm32f4xx_dma_data_s  stm32f4xx_uart1_dma_tx = STM32F4XX_UART1_TX_DMA27;
/** @brief USART1 RX DMA 通道 (DMA2 Stream2/Ch4) */
struct stm32f4xx_dma_data_s  stm32f4xx_uart1_dma_rx = STM32F4XX_UART1_RX_DMA22;

/*--------- UART4 (ttyS4 - SBUS) ---------*/

/** @brief UART4 TXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart4_txd  = STM32F4XX_UART4_TXD_PIN2;
/** @brief UART4 RXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart4_rxd  = STM32F4XX_UART4_RXD_PIN2;
/** @brief UART4 通讯数据配置 */
struct stm32f4xx_uart_data_s stm32f4xx_uart4_data = STM32F4XX_UART4_DATA;
/** @brief UART4 串口抽象实例 */
struct lt_serial_s           stm32f4xx_serial4;

/*--------- UART5 (ttyS5 - GPS) ---------*/

/** @brief UART5 TXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart5_txd  = STM32F4XX_UART5_TXD_PIN1;
/** @brief UART5 RXD 引脚配置 */
struct stm32f4xx_gpio_s      stm32f4xx_uart5_rxd  = STM32F4XX_UART5_RXD_PIN1;
/** @brief UART5 通讯数据配置 */
struct stm32f4xx_uart_data_s stm32f4xx_uart5_data = STM32F4XX_UART5_DATA;
/** @brief UART5 串口抽象实例 */
struct lt_serial_s           stm32f4xx_serial5;

/** @brief UART5 TX DMA 通道 */
struct stm32f4xx_dma_data_s  stm32f4xx_uart5_dma_tx = STM32F4XX_UART5_TX_DMA17;
/** @brief UART5 RX DMA 通道 */
struct stm32f4xx_dma_data_s  stm32f4xx_uart5_dma_rx = STM32F4XX_UART5_RX_DMA10;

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

void     mpu6000_register(void);
void     icm40607_register(void);
void     lsm303d_register(void);
int32_t  ist8310_register(void);
int32_t  qmc5883_register(void);
int32_t  spl06_spi_register(void);
int32_t  stm32f4xx_pwm_register(void);
int32_t  flash_dev_register(void);
int32_t  bmp280_register(void);
int32_t  stm32f4xx_rgbled2_register(void);
int32_t  stm32f4xx_keys_register(void);

/**
 * @brief  板级初始化入口
 * @details 完成板级硬件初始化流程：
 *          - 初始化 LiteOS 设备框架
 *          - 初始化 SPI 和 I2C 总线
 *          - 注册各串口设备（ttyS1/ttyS4/ttyS5/ttyS6）
 *          - 注册 SPI1 和 I2C1/I2C2 总线
 *          - 注册板载传感器和外设
 * @retval None
 */
void board_initialize(void)
{
    lt_dev_init();
    spi_init();
    i2c_init();

    /* 注册 USART1 - Shell 控制台 */
    stm32f4xx_uart1_data.txd = &stm32f4xx_uart1_txd;
    stm32f4xx_uart1_data.rxd = &stm32f4xx_uart1_rxd;
    stm32f4xx_uart1_data.dma_tx = &stm32f4xx_uart1_dma_tx;
    stm32f4xx_uart1_data.dma_rx = &stm32f4xx_uart1_dma_rx;
    stm32f4_serial_register("ttyS1",&stm32f4xx_serial1,&stm32f4xx_uart1_data,LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | LT_DEVICE_FLAG_DMA_TX | LT_DEVICE_FLAG_DMA_RX | O_RDWR);

    /* 注册 UART4 - SBUS 接收机 */
    stm32f4xx_uart4_data.txd = &stm32f4xx_uart4_txd;
    stm32f4xx_uart4_data.rxd = &stm32f4xx_uart4_rxd;
    stm32f4_serial_register("ttyS4",&stm32f4xx_serial4,&stm32f4xx_uart4_data,LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | O_RDWR);

    /* 注册 UART5 - GPS */
    stm32f4xx_uart5_data.txd = &stm32f4xx_uart5_txd;
    stm32f4xx_uart5_data.rxd = &stm32f4xx_uart5_rxd;
    stm32f4xx_uart5_data.dma_tx = &stm32f4xx_uart5_dma_tx;
    stm32f4xx_uart5_data.dma_rx = &stm32f4xx_uart5_dma_rx;
    stm32f4_serial_register("ttyS5",&stm32f4xx_serial5,&stm32f4xx_uart5_data,LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | LT_DEVICE_FLAG_DMA_TX | LT_DEVICE_FLAG_DMA_RX | O_RDWR);

    /* 注册 USART6 - PILink */
    stm32f4xx_uart6_data.txd = &stm32f4xx_uart6_txd;
    stm32f4xx_uart6_data.rxd = &stm32f4xx_uart6_rxd;
    stm32f4xx_uart6_data.dma_tx = &stm32f4xx_uart6_dma_tx;
    stm32f4xx_uart6_data.dma_rx = &stm32f4xx_uart6_dma_rx;
    stm32f4_serial_register("ttyS6",&stm32f4xx_serial6,&stm32f4xx_uart6_data,LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | LT_DEVICE_FLAG_DMA_TX | LT_DEVICE_FLAG_DMA_RX | O_RDWR);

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
    icm40607_register();
    //spl06_spi_register();
    //qmc5883_register();
    stm32f4xx_pwm_register();
    //flash_dev_register();
    stm32f4xx_rgbled_register();
}

/**
 * @brief  执行器力矩混控矩阵
 * @details 定义四旋翼 X 型布局的力矩分配矩阵：
 *          电机排列：
 *           0(Roll-)  1(Roll+)
 *              \    /
 *               \  /
 *               /  \
 *              /    \
 *           3(Pitch+) 2(Pitch-)
 *          矩阵每行对应通道的 [Roll, Pitch, Yaw] 力矩系数。
 */
const float actuator_torque_mix_matrix[PWM_OUTPUT_CHANNEL_NUM][3] =
{
    {  0.000000, -0.500000,  1.000000},
    {  0.000000, -0.500000, -1.000000},
    {  1.000000,  0.500000,  0.000000},
    { -1.000000,  0.500000,  0.000000},
    {  0.000000,  0.000000,  0.000000},
    {  0.000000,  0.000000,  0.000000},
};

/**
 * @brief  执行器力混控矩阵
 * @details 定义四旋翼 X 型布局的推力分配矩阵。
 *          矩阵每行对应通道的 [X, Y, Z] 推力系数，
 *          四个电机均提供正向 Z 轴推力。
 */
const float actuator_force_mix_matrix[PWM_OUTPUT_CHANNEL_NUM][3] =
{
    {  0.000000,  0.000000,  1.000000},
    {  0.000000,  0.000000,  1.000000},
    {  0.000000,  0.000000,  1.000000},
    {  0.000000,  0.000000,  1.000000},
    {  0.000000,  0.000000,  0.000000},
    {  0.000000,  0.000000,  0.000000},
};
