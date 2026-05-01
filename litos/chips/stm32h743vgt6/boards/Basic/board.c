/**
 * @file    board.c
 * @brief   STM32H743 Basic 板级初始化实现 (STM32H743VGT6)
 * @author  litos 团队
 * @date    2024
 *
 * @par ChangeLog:
 * - 初始版本：实现系统时钟配置（HSE+PLL 480MHz）、MPU 配置、SPI/串口初始化
 *
 * @note STM32H743VGT6 Basic 开发板的硬件初始化实现。
 *       系统主频 480MHz，使用 HSE 外部晶振 + PLL。
 *       包含 MPU 配置以确保系统安全。
 */

#include "stm32h7xx_ll_rcc.h"
#include "stm32h7xx_ll_bus.h"
#include "stm32h7xx_ll_system.h"
#include "stm32h7xx_ll_cortex.h"
#include "stm32h7xx_ll_utils.h"
#include "stm32h7xx_ll_usart.h"
#include "stm32h7xx_ll_gpio.h"
#include "stm32h7xx_ll_pwr.h"

#include "board.h"
#include "device.h"
#include "spi.h"

/**
 * @brief  系统时钟配置
 * @details 配置 STM32H743 系统时钟：
 *          - HSE 外部晶振作为 PLL1 时钟源（8MHz）
 *          - PLL1 倍频至 480MHz (8MHz / 1 * 120 / 2 = 480MHz)
 *          - HCLK = 240MHz (AHB 2 分频)
 *          - PLL1Q 用于 48MHz 外设
 *          - Flash 等待周期设为 4
 * @retval None
 */
void SystemClock_Config(void)
{
  LL_FLASH_SetLatency(LL_FLASH_LATENCY_4);
  while(LL_FLASH_GetLatency()!= LL_FLASH_LATENCY_4);

  LL_PWR_ConfigSupply(LL_PWR_LDO_SUPPLY);
  LL_PWR_SetRegulVoltageScaling(LL_PWR_REGU_VOLTAGE_SCALE0);
  while (LL_PWR_IsActiveFlag_VOS() == 0);

  LL_RCC_HSE_Enable();
  while(LL_RCC_HSE_IsReady() != 1);

  LL_RCC_PLL_SetSource(LL_RCC_PLLSOURCE_HSE);
  LL_RCC_PLL1P_Enable();
  LL_RCC_PLL1Q_Enable();
  LL_RCC_PLL1_SetVCOInputRange(LL_RCC_PLLINPUTRANGE_8_16);
  LL_RCC_PLL1_SetVCOOutputRange(LL_RCC_PLLVCORANGE_WIDE);
  LL_RCC_PLL1_SetM(1);
  LL_RCC_PLL1_SetN(120);
  LL_RCC_PLL1_SetP(2);
  LL_RCC_PLL1_SetQ(24);
  LL_RCC_PLL1_SetR(2);
  LL_RCC_PLL1_Enable();
  while(LL_RCC_PLL1_IsReady() != 1);

  LL_RCC_SetAHBPrescaler(LL_RCC_AHB_DIV_2);
  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL1);
  while(LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL1);

  LL_RCC_SetSysPrescaler(LL_RCC_SYSCLK_DIV_1);
  LL_RCC_SetAHBPrescaler(LL_RCC_AHB_DIV_2);
  LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_2);
  LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_2);
  LL_RCC_SetAPB3Prescaler(LL_RCC_APB3_DIV_2);
  LL_RCC_SetAPB4Prescaler(LL_RCC_APB4_DIV_2);

  LL_SetSystemCoreClock(480000000);

  /* 配置 SysTick：1ms 中断 */
  LL_SYSTICK_SetClkSource(LL_SYSTICK_CLKSOURCE_HCLK);
  SysTick_Config(SystemCoreClock / 1000);  /* 1ms Tick */
  NVIC_SetPriority(SysTick_IRQn, 15);
}

/**
 * @brief  外设常用时钟配置
 * @details 配置 PLL2 和 PLL3 用于外设时钟：
 *          - PLL2：用于 SPI/I2S 等外设（HSE/2 * 60 / 4 = 60MHz）
 *          - PLL3：用于 USB/SDMMC 等外设（HSE/4 * 80 / 10 = 16MHz Q 输出）
 * @retval None
 */
void PeriphCommonClock_Config(void)
{
  LL_RCC_PLL2P_Enable();
  LL_RCC_PLL2_SetVCOInputRange(LL_RCC_PLLINPUTRANGE_4_8);
  LL_RCC_PLL2_SetVCOOutputRange(LL_RCC_PLLVCORANGE_WIDE);
  LL_RCC_PLL2_SetM(2);
  LL_RCC_PLL2_SetN(60);
  LL_RCC_PLL2_SetP(4);
  LL_RCC_PLL2_SetQ(2);
  LL_RCC_PLL2_SetR(2);
  LL_RCC_PLL2_Enable();

   /* 等待 PLL2 就绪 */
  while(LL_RCC_PLL2_IsReady() != 1)
  {
  }

  LL_RCC_PLL3Q_Enable();
  LL_RCC_PLL3_SetVCOInputRange(LL_RCC_PLLINPUTRANGE_2_4);
  LL_RCC_PLL3_SetVCOOutputRange(LL_RCC_PLLVCORANGE_MEDIUM);
  LL_RCC_PLL3_SetM(4);
  LL_RCC_PLL3_SetN(80);
  LL_RCC_PLL3_SetP(2);
  LL_RCC_PLL3_SetQ(10);
  LL_RCC_PLL3_SetR(2);
  LL_RCC_PLL3_Enable();

   /* 等待 PLL3 就绪 */
  while(LL_RCC_PLL3_IsReady() != 1)
  {
  }
}

/**
 * @brief  MPU 配置
 * @details 配置存储保护单元（MPU）：
 *          - 默认禁止整个 4GB 地址空间的访问
 *          - 仅特权模式可访问
 *          - 关闭指令访问、共享、非缓存、非缓冲
 *          需要使能 MPU 后才能正常工作。
 * @retval None
 */
void MPU_Config(void)
{
  /* 禁止 MPU */
  LL_MPU_Disable();

  /* 配置区域 0：整个 4GB 空间，无访问权限 */
  LL_MPU_ConfigRegion(LL_MPU_REGION_NUMBER0, 0x87, 0x0,
                      LL_MPU_REGION_SIZE_4GB | LL_MPU_TEX_LEVEL0 |
                      LL_MPU_REGION_NO_ACCESS | LL_MPU_INSTRUCTION_ACCESS_DISABLE |
                      LL_MPU_ACCESS_SHAREABLE | LL_MPU_ACCESS_NOT_CACHEABLE |
                      LL_MPU_ACCESS_NOT_BUFFERABLE);

  /* 使能 MPU，特权模式默认 */
  LL_MPU_Enable(LL_MPU_CTRL_PRIVILEGED_DEFAULT);
}

/**
 * @brief  CPU 初始化
 * @details 完成 STM32H743 核心初始化：
 *          1. 配置 MPU 存储保护
 *          2. 配置系统时钟（480MHz）
 *          3. 配置外设时钟（PLL2/PLL3）
 * @retval None
 */
void cpu_initialize(void)
{
    /* 1. 配置 MPU */
    MPU_Config();

    /* 2. 配置时钟 */
    SystemClock_Config();

    /* 3. 配置其他外设时钟 */
    PeriphCommonClock_Config();
}

/*============================ 串口配置 ============================*/

#include "drv_serial.h"

/** @brief UART4 TXD 引脚配置 */
struct stm32h7xx_gpio_s       stm32h7xx_uart4_txd  = STM32H7XX_UART4_TXD_PIN1;
/** @brief UART4 RXD 引脚配置 */
struct stm32h7xx_gpio_s       stm32h7xx_uart4_rxd  = STM32H7XX_UART4_RXD_PIN1;
/** @brief UART4 通讯数据配置 */
struct stm32h7xx_uart_data_s  stm32h7xx_uart4_data = STM32H7XX_UART4_DATA;
/** @brief UART4 串口抽象实例 */
struct lt_serial_s            stm32h7xx_serial4;

/*============================ SPI1 引脚定义 ============================*/

#include "drv_spi.h"

/** @brief SPI1 MISO 引脚配置 */
struct stm32h7xx_gpio_s        stm32h7xx_spi1_miso = STM32H7XX_SPI1_MISO_PIN1;
/** @brief SPI1 MOSI 引脚配置 */
struct stm32h7xx_gpio_s        stm32h7xx_spi1_mosi = STM32H7XX_SPI1_MOSI_PIN1;
/** @brief SPI1 SCK 引脚配置 */
struct stm32h7xx_gpio_s        stm32h7xx_spi1_sck  = STM32H7XX_SPI1_SCK_PIN1;

/**
 * @brief  SPI1 片选引脚初始化
 * @details 初始化 GPIOA Pin4 和 GPIOC Pin4 为推挽输出，默认置高。
 * @retval None
 */
void stm32h7_spi1_cs_init(void)
{
  LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

  LL_AHB4_GRP1_EnableClock(LL_AHB4_GRP1_PERIPH_GPIOA);
  LL_AHB4_GRP1_EnableClock(LL_AHB4_GRP1_PERIPH_GPIOC);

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
 * @details id=1 选通 GPIOA Pin4，id=2 选通 GPIOC Pin4。
 * @param[in] id 从设备 ID (1 或 2)
 * @retval None
 */
void stm32h7_spi1_cs_take(int32_t id)
{
  if(id == 1){
    LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_4);
  }

  if(id == 2){
    LL_GPIO_ResetOutputPin(GPIOC, LL_GPIO_PIN_4);
  }
}

/**
 * @brief  SPI1 片选释放
 * @details id=1 释放 GPIOA Pin4，id=2 释放 GPIOC Pin4。
 * @param[in] id 从设备 ID (1 或 2)
 * @retval None
 */
void stm32h7_spi1_cs_release(int32_t id)
{
  if(id == 1){
    LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_4);
  }

  if(id == 2){
    LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_4);
  }
}

/** @brief SPI1 适配器数据 */
struct stm32h7xx_spi_adapter_s stm32h7xx_spi1 = STM32H7XX_SPI1_DATA;
/** @brief SPI1 抽象总线实例 */
struct lt_spi_adapter_s stm32h7xx_spi_bus1;

/*============================ 外设注册函数声明 ============================*/

int stm32h7_gpio_register(void);
void icm42688_register(void);

/**
 * @brief  板级初始化入口
 * @details 完成 STM32H743 Basic 底板初始化：
 *          - 初始化 LiteOS 设备框架、SPI 总线
 *          - 注册 UART4 (ttyS4) 串口设备
 *          - 注册 SPI1 总线及片选回调
 *          - 注册 ICM42688 IMU 和 GPIO 设备
 * @retval None
 */
void board_initialize(void)
{
    lt_dev_init();
    spi_init();
    /* i2c_init(); */  /* I2C 暂未使用 */

    /* 注册 UART4 - Shell 控制台 */
    stm32h7xx_uart4_data.txd = &stm32h7xx_uart4_txd;
    stm32h7xx_uart4_data.rxd = &stm32h7xx_uart4_rxd;
    stm32h7xx_serial_register("ttyS4", &stm32h7xx_serial4, &stm32h7xx_uart4_data,
                              LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | O_RDWR);

    /* 注册 SPI1 总线 */
    stm32h7xx_spi1.miso = &stm32h7xx_spi1_miso;
    stm32h7xx_spi1.mosi = &stm32h7xx_spi1_mosi;
    stm32h7xx_spi1.sck  = &stm32h7xx_spi1_sck;
    stm32h7xx_spi_register(1, &stm32h7xx_spi_bus1, &stm32h7xx_spi1);
    spi_adapter_attach_cs(&stm32h7xx_spi_bus1, stm32h7_spi1_cs_init,
                          stm32h7_spi1_cs_take, stm32h7_spi1_cs_release);

    /* 注册传感器和外设 */
    icm42688_register();
    stm32h7_gpio_register();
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
 * @brief  执行器力矩混控矩阵
 * @details 四旋翼 X 型布局力矩分配：
 *           0      1
 *            \    /
 *             \  /
 *             /  \
 *            /    \
 *           3      2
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
 * @details 4 个电机均提供 Z 轴正方向推力。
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
