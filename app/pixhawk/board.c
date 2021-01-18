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
#define NVIC_PRIORITYGROUP_0         ((uint32_t)0x00000007) /*!< 0 bit  for pre-emption priority,
                                                                 4 bits for subpriority */
#define NVIC_PRIORITYGROUP_1         ((uint32_t)0x00000006) /*!< 1 bit  for pre-emption priority,
                                                                 3 bits for subpriority */
#define NVIC_PRIORITYGROUP_2         ((uint32_t)0x00000005) /*!< 2 bits for pre-emption priority,
                                                                 2 bits for subpriority */
#define NVIC_PRIORITYGROUP_3         ((uint32_t)0x00000004) /*!< 3 bits for pre-emption priority,
                                                                 1 bit  for subpriority */
#define NVIC_PRIORITYGROUP_4         ((uint32_t)0x00000003) /*!< 4 bits for pre-emption priority,
                                                                 0 bit  for subpriority */
#endif

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */

  
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
//void SystemClock_Config(void)
//{
//  LL_FLASH_SetLatency(LL_FLASH_LATENCY_0);

//  if(LL_FLASH_GetLatency() != LL_FLASH_LATENCY_0)
//  {
//    Error_Handler();  
//  }
//  LL_PWR_SetRegulVoltageScaling(LL_PWR_REGU_VOLTAGE_SCALE1);
//  LL_RCC_HSI_SetCalibTrimming(16);
//  LL_RCC_HSI_Enable();

//   /* Wait till HSI is ready */
//  while(LL_RCC_HSI_IsReady() != 1)
//  {
//    
//  }
//  LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
//  LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);
//  LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_1);
//  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSI);

//   /* Wait till System clock is ready */
//  while(LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_HSI)
//  {
//  
//  }
//  LL_Init1msTick(16000000);
//  LL_SetSystemCoreClock(16000000);
//  LL_RCC_SetTIMPrescaler(LL_RCC_TIM_PRESCALER_TWICE);
//}

void SystemClock_Config(void)
{
  LL_FLASH_SetLatency(LL_FLASH_LATENCY_5);
  while(LL_FLASH_GetLatency()!= LL_FLASH_LATENCY_5)
  {
  }
  LL_PWR_SetRegulVoltageScaling(LL_PWR_REGU_VOLTAGE_SCALE1);
  LL_PWR_DisableOverDriveMode();
  LL_RCC_HSE_Enable();

   /* Wait till HSE is ready */
  while(LL_RCC_HSE_IsReady() != 1)
  {

  }
  LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_HSE, LL_RCC_PLLM_DIV_12, 168, LL_RCC_PLLP_DIV_2);
  LL_RCC_PLL_Enable();

   /* Wait till PLL is ready */
  while(LL_RCC_PLL_IsReady() != 1)
  {

  }
  LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
  LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_4);
  LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_2);
  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL);

   /* Wait till System clock is ready */
  while(LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL)
  {

  }
  LL_SetSystemCoreClock(168000000);
  LL_RCC_SetTIMPrescaler(LL_RCC_TIM_PRESCALER_TWICE);
}

void cpu_initialize(void)
{
    NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
    
    LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);
    
    SystemClock_Config();
}

struct stm32f4xx_gpio_s       stm32f4xx_i2c1_scl = STM32F4XX_I2C1_SCL_PIN1;
struct stm32f4xx_gpio_s       stm32f4xx_i2c1_sda = STM32F4XX_I2C1_SDA_PIN1;

struct stm32f4xx_i2c_adapter  stm32f4xx_i2c1;
struct lt_i2c_adapter_s       stm32f4xx_i2c_bus1;

struct stm32f4xx_gpio_s       stm32f4xx_i2c2_scl = STM32F4XX_I2C2_SCL_PIN1;
struct stm32f4xx_gpio_s       stm32f4xx_i2c2_sda = STM32F4XX_I2C2_SDA_PIN1;

struct stm32f4xx_i2c_adapter  stm32f4xx_i2c2;
struct lt_i2c_adapter_s       stm32f4xx_i2c_bus2;
    

struct stm32f4xx_gpio_s        stm32f4xx_spi1_miso = STM32F4XX_SPI1_MISO_PIN1;
struct stm32f4xx_gpio_s        stm32f4xx_spi1_mosi = STM32F4XX_SPI1_MOSI_PIN1;
struct stm32f4xx_gpio_s        stm32f4xx_spi1_sck  = STM32F4XX_SPI1_SCK_PIN1;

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

struct stm32f4xx_spi_adapter_s stm32f4xx_spi1 = STM32F4XX_SPI1_DATA;
struct lt_spi_adapter_s stm32f4xx_spi_bus1;


/***************   serial config   *************/

struct stm32f4xx_gpio_s      stm32f4xx_uart2_txd  = STM32F4XX_UART2_TXD_PIN1;
struct stm32f4xx_gpio_s      stm32f4xx_uart2_rxd  = STM32F4XX_UART2_RXD_PIN1;
struct stm32f4xx_uart_data_s stm32f4xx_uart2_data = STM32F4XX_UART2_DATA;
struct lt_serial_s           stm32f4xx_serial2;

struct stm32f4xx_gpio_s      stm32f4xx_uart3_txd  = STM32F4XX_UART3_TXD_PIN2;
struct stm32f4xx_gpio_s      stm32f4xx_uart3_rxd  = STM32F4XX_UART3_RXD_PIN2;
struct stm32f4xx_uart_data_s stm32f4xx_uart3_data = STM32F4XX_UART3_DATA;
struct lt_serial_s           stm32f4xx_serial3;

struct stm32f4xx_gpio_s      stm32f4xx_uart4_txd  = STM32F4XX_UART4_TXD_PIN1;
struct stm32f4xx_gpio_s      stm32f4xx_uart4_rxd  = STM32F4XX_UART4_RXD_PIN1;
struct stm32f4xx_uart_data_s stm32f4xx_uart4_data = STM32F4XX_UART4_DATA;
struct lt_serial_s           stm32f4xx_serial4;

struct stm32f4xx_dma_data_s  stm32f4xx_uart7_dma_tx = STM32F4XX_UART7_TX_DMA15;
struct stm32f4xx_dma_data_s  stm32f4xx_uart7_dma_rx = STM32F4XX_UART7_RX_DMA13;

struct stm32f4xx_gpio_s      stm32f4xx_uart7_txd  = STM32F4XX_UART7_TXD_PIN1;
struct stm32f4xx_gpio_s      stm32f4xx_uart7_rxd  = STM32F4XX_UART7_RXD_PIN1;
struct stm32f4xx_uart_data_s stm32f4xx_uart7_data = STM32F4XX_UART7_DATA;
struct lt_serial_s           stm32f4xx_serial7;


struct stm32f4xx_dma_data_s  stm32f4xx_uart8_dma_tx = STM32F4XX_UART8_TX_DMA10;
struct stm32f4xx_dma_data_s  stm32f4xx_uart8_dma_rx = STM32F4XX_UART8_RX_DMA16;

struct stm32f4xx_gpio_s      stm32f4xx_uart8_txd  = STM32F4XX_UART8_TXD_PIN1;
struct stm32f4xx_gpio_s      stm32f4xx_uart8_rxd  = STM32F4XX_UART8_RXD_PIN1;
struct stm32f4xx_uart_data_s stm32f4xx_uart8_data = STM32F4XX_UART8_DATA;
struct lt_serial_s           stm32f4xx_serial8;


int  stm32_spi2_init(void);
int  oled_register(void);
void stm32f4_serial_init(void);
void mpu6000_register(void);
void lsm303d_register(void);
int ist8310_register(void);
int stm32f4xx_pwm_register(void);

void board_initialize(void)
{
    cpu_initialize();
    
    stm32f4xx_uart2_data.txd = &stm32f4xx_uart2_txd;
    stm32f4xx_uart2_data.rxd = &stm32f4xx_uart2_rxd;
    stm32f4_serial_register("ttyS1",&stm32f4xx_serial2,&stm32f4xx_uart2_data,LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | O_RDWR);
    
    stm32f4xx_uart4_data.txd = &stm32f4xx_uart4_txd;
    stm32f4xx_uart4_data.rxd = &stm32f4xx_uart4_rxd;
    stm32f4_serial_register("ttyS2",&stm32f4xx_serial4,&stm32f4xx_uart4_data,LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | O_RDWR);
    
    stm32f4xx_uart3_data.txd = &stm32f4xx_uart3_txd;
    stm32f4xx_uart3_data.rxd = &stm32f4xx_uart3_rxd;
    stm32f4_serial_register("ttyS3",&stm32f4xx_serial3,&stm32f4xx_uart3_data,LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | O_RDWR);
    
    
    stm32f4xx_uart8_data.txd = &stm32f4xx_uart8_txd;
    stm32f4xx_uart8_data.rxd = &stm32f4xx_uart8_rxd;
    stm32f4xx_uart8_data.dma_tx = &stm32f4xx_uart8_dma_tx;
    stm32f4xx_uart8_data.dma_rx = &stm32f4xx_uart8_dma_rx;
    stm32f4_serial_register("ttyS4",&stm32f4xx_serial8,&stm32f4xx_uart8_data,LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | LT_DEVICE_FLAG_DMA_TX | LT_DEVICE_FLAG_DMA_RX | O_RDWR);
    
    stm32f4xx_uart7_data.txd = &stm32f4xx_uart7_txd;
    stm32f4xx_uart7_data.rxd = &stm32f4xx_uart7_rxd;
    stm32f4xx_uart7_data.dma_tx = &stm32f4xx_uart7_dma_tx;
    stm32f4xx_uart7_data.dma_rx = &stm32f4xx_uart7_dma_rx;
    stm32f4_serial_register("ttyS5",&stm32f4xx_serial7,&stm32f4xx_uart7_data,LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | LT_DEVICE_FLAG_DMA_TX | LT_DEVICE_FLAG_DMA_RX | O_RDWR);
    
    stm32f4xx_spi1.mosi       = &stm32f4xx_spi1_mosi, 
    stm32f4xx_spi1.miso       = &stm32f4xx_spi1_miso,
    stm32f4xx_spi1.sck        = &stm32f4xx_spi1_sck, 
    stm32f4xx_spi_register(0,&stm32f4xx_spi_bus1,&stm32f4xx_spi1);
    spi_adapter_attach_cs(&stm32f4xx_spi_bus1,stm32f4_spi1_cs_init,stm32f4_spi1_cs_take,stm32f4_spi1_cs_release);
    
    stm32f4xx_i2c1.scl        = &stm32f4xx_i2c1_scl;
    stm32f4xx_i2c1.sda        = &stm32f4xx_i2c1_sda;
    stm32f4xx_i2c1.delay_num  = 5;
    stm32f4xx_i2c_register(0,&stm32f4xx_i2c_bus1, &stm32f4xx_i2c1);
    
    stm32f4xx_i2c2.scl        = &stm32f4xx_i2c2_scl;
    stm32f4xx_i2c2.sda        = &stm32f4xx_i2c2_sda;
    stm32f4xx_i2c2.delay_num  = 5;
    stm32f4xx_i2c_register(1,&stm32f4xx_i2c_bus2, &stm32f4xx_i2c2);
    
    mpu6000_register();
    lsm303d_register();
    ist8310_register();
    stm32f4xx_pwm_register();
}
