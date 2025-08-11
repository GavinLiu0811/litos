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

  // //如果使用 SysTick：在 main 或此处添加如下

  LL_SYSTICK_SetClkSource(LL_SYSTICK_CLKSOURCE_HCLK);
  SysTick_Config(SystemCoreClock / 1000);  // 1ms Tick
  NVIC_SetPriority(SysTick_IRQn, 15);
}

/**
  * @brief Peripherals Common Clock Configuration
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

   /* Wait till PLL is ready */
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

  
   /* Wait till PLL is ready */
  while(LL_RCC_PLL3_IsReady() != 1)
  {
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{

  /* Disables the MPU */
  LL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  LL_MPU_ConfigRegion(LL_MPU_REGION_NUMBER0, 0x87, 0x0, LL_MPU_REGION_SIZE_4GB|LL_MPU_TEX_LEVEL0|LL_MPU_REGION_NO_ACCESS|LL_MPU_INSTRUCTION_ACCESS_DISABLE|LL_MPU_ACCESS_SHAREABLE|LL_MPU_ACCESS_NOT_CACHEABLE|LL_MPU_ACCESS_NOT_BUFFERABLE);
  /* Enables the MPU */
  LL_MPU_Enable(LL_MPU_CTRL_PRIVILEGED_DEFAULT);

}

void cpu_initialize(void)
{
    // 1. 配置 MPU
    MPU_Config();

    // 2. 配置时钟
    SystemClock_Config();

    // 4. 配置其他外设时钟
    PeriphCommonClock_Config();

    //test();
}   


#include "drv_serial.h"

struct stm32h7xx_gpio_s       stm32h7xx_uart4_txd  = STM32H7XX_UART4_TXD_PIN1;
struct stm32h7xx_gpio_s       stm32h7xx_uart4_rxd  = STM32H7XX_UART4_RXD_PIN1;
struct stm32h7xx_uart_data_s  stm32h7xx_uart4_data = STM32H7XX_UART4_DATA;
struct lt_serial_s            stm32h7xx_serial4;



#include "drv_spi.h"

struct stm32h7xx_gpio_s        stm32h7xx_spi1_miso = STM32H7XX_SPI1_MISO_PIN1;
struct stm32h7xx_gpio_s        stm32h7xx_spi1_mosi = STM32H7XX_SPI1_MOSI_PIN1;
struct stm32h7xx_gpio_s        stm32h7xx_spi1_sck  = STM32H7XX_SPI1_SCK_PIN1;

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

void stm32h7_spi1_cs_take(int32_t id)
{
	if(id == 1){
    LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_4);
	}
	
	if(id == 2){
		LL_GPIO_ResetOutputPin(GPIOC, LL_GPIO_PIN_4);
	} 
}

void stm32h7_spi1_cs_release(int32_t id)
{
	if(id == 1){
    LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_4);
	}
	
	if(id == 2){
		LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_4);
	}
}

// struct stm32h7xx_soft_spi_adapter_s stm32h7xx_soft_spi1 = {
//   .mosi = &stm32h7xx_spi1_mosi,
//   .miso = &stm32h7xx_spi1_miso,
//   .sck  = &stm32h7xx_spi1_sck,
//   .max_speed = 4000000,
// };


struct stm32h7xx_spi_adapter_s stm32h7xx_spi1 = STM32H7XX_SPI1_DATA;

struct lt_spi_adapter_s stm32h7xx_spi_bus1;


int stm32h7_gpio_register(void);
void icm42688_register(void);


void board_initialize(void)
{
    lt_dev_init();
    spi_init();
    // i2c_init();

    stm32h7xx_uart4_data.txd = &stm32h7xx_uart4_txd;
    stm32h7xx_uart4_data.rxd = &stm32h7xx_uart4_rxd;

    stm32h7xx_serial_register("ttyS4", &stm32h7xx_serial4, &stm32h7xx_uart4_data, LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | O_RDWR);
 
    //stm32h7xx_soft_spi_register(1,&stm32h7xx_spi_bus1, &stm32h7xx_soft_spi1);
    
    stm32h7xx_spi1.miso = &stm32h7xx_spi1_miso;
    stm32h7xx_spi1.mosi = &stm32h7xx_spi1_mosi;
    stm32h7xx_spi1.sck  = &stm32h7xx_spi1_sck;

    stm32h7xx_spi_register(1,&stm32h7xx_spi_bus1, &stm32h7xx_spi1);
    spi_adapter_attach_cs(&stm32h7xx_spi_bus1,stm32h7_spi1_cs_init,stm32h7_spi1_cs_take,stm32h7_spi1_cs_release);

    icm42688_register();
    stm32h7_gpio_register();
}


void board_reboot(void)
{
  NVIC_SystemReset();
}



/*   
 *   0      1
 *    \    /
 *     \  /
 *     /  \
 *    /    \
 *   3      2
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

const float actuator_force_mix_matrix[PWM_OUTPUT_CHANNEL_NUM][3] = 
{
    {  0.000000,  0.000000,  1.000000},
    {  0.000000,  0.000000,  1.000000},
    {  0.000000,  0.000000,  1.000000},
    {  0.000000,  0.000000,  1.000000},
    {  0.000000,  0.000000,  0.000000},
    {  0.000000,  0.000000,  0.000000},
};