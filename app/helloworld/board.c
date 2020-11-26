#include "stm32f4xx_ll_rcc.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_system.h"
#include "stm32f4xx_ll_utils.h"
#include "stm32f4xx_ll_pwr.h"
#include "stm32f4xx.h"

#include "drv_spi_stm32f4xx.h"
#include "drv_serial_stm32f4xx.h"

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
void SystemClock_Config(void)
{
  LL_FLASH_SetLatency(LL_FLASH_LATENCY_0);

  if(LL_FLASH_GetLatency() != LL_FLASH_LATENCY_0)
  {
    Error_Handler();  
  }
  LL_PWR_SetRegulVoltageScaling(LL_PWR_REGU_VOLTAGE_SCALE1);
  LL_RCC_HSI_SetCalibTrimming(16);
  LL_RCC_HSI_Enable();

   /* Wait till HSI is ready */
  while(LL_RCC_HSI_IsReady() != 1)
  {
    
  }
  LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
  LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);
  LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_1);
  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSI);

   /* Wait till System clock is ready */
  while(LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_HSI)
  {
  
  }
  LL_Init1msTick(16000000);
  LL_SetSystemCoreClock(16000000);
  LL_RCC_SetTIMPrescaler(LL_RCC_TIM_PRESCALER_TWICE);
}


void cpu_initialize(void)
{
    NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
    
    LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);
    
    SystemClock_Config();
	
	if ( SysTick_Config( SystemCoreClock / 1000 ) ) {
        /* Capture error */
        while ( 1 );
    }
}

/*************     spi config    **************/

struct stm32f4xx_gpio_s        stm32f4xx_spi1_miso = STM32F4XX_SPI1_MISO_PIN1;
struct stm32f4xx_gpio_s        stm32f4xx_spi1_mosi = STM32F4XX_SPI1_MOSI_PIN1;
struct stm32f4xx_gpio_s        stm32f4xx_spi1_sck  = STM32F4XX_SPI1_SCK_PIN1;


void stm32f4_spi1_cs_init(void)
{
    LL_GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
	LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOB);
	LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOD);
    
    GPIO_InitStruct.Pin = LL_GPIO_PIN_0 | LL_GPIO_PIN_1;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	LL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	
	GPIO_InitStruct.Pin = LL_GPIO_PIN_1 |LL_GPIO_PIN_10;
	LL_GPIO_Init(GPIOD, &GPIO_InitStruct);
    
    GPIO_InitStruct.Pin = LL_GPIO_PIN_10;
	LL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    
    LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_0 | LL_GPIO_PIN_1);
    LL_GPIO_SetOutputPin(GPIOD, LL_GPIO_PIN_1 | LL_GPIO_PIN_10);
    LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_10);
}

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
}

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
}

struct stm32f4xx_spi_adapter_s stm32f4xx_spi1 = {
    .SPIx         = SPI1,
    .clock        = LL_APB2_GRP1_PERIPH_SPI1,
    .enable_clock = LL_APB2_GRP1_EnableClock,
    .mosi         = &stm32f4xx_spi1_mosi,
    .miso         = &stm32f4xx_spi1_miso,
    .sck          = &stm32f4xx_spi1_sck,
    .max_speed    = 24000000,
};

struct lt_spi_adapter_s stm32f4xx_spi_bus1;



/***************   serial config   *************/

struct stm32f4xx_gpio_s      stm32f4xx_uart1_txd  = STM32F4XX_UART1_TXD_PIN1;
struct stm32f4xx_gpio_s      stm32f4xx_uart1_rxd  = STM32F4XX_UART1_RXD_PIN1;
struct stm32f4xx_uart_data_s stm32f4xx_uart1_data = STM32F4XX_UART1_DATA;
struct lt_serial_s           stm32f4xx_serial1;

struct stm32f4xx_gpio_s      stm32f4xx_uart2_txd  = STM32F4XX_UART2_TXD_PIN1;
struct stm32f4xx_gpio_s      stm32f4xx_uart2_rxd  = STM32F4XX_UART2_RXD_PIN1;
struct stm32f4xx_uart_data_s stm32f4xx_uart2_data = STM32F4XX_UART2_DATA;
struct lt_serial_s           stm32f4xx_serial2;

struct stm32f4xx_gpio_s      stm32f4xx_uart3_txd  = STM32F4XX_UART3_TXD_PIN1;
struct stm32f4xx_gpio_s      stm32f4xx_uart3_rxd  = STM32F4XX_UART3_RXD_PIN1;
struct stm32f4xx_uart_data_s stm32f4xx_uart3_data = STM32F4XX_UART3_DATA;
struct lt_serial_s           stm32f4xx_serial3;

struct stm32f4xx_gpio_s      stm32f4xx_uart4_txd  = STM32F4XX_UART4_TXD_PIN1;
struct stm32f4xx_gpio_s      stm32f4xx_uart4_rxd  = STM32F4XX_UART4_RXD_PIN1;
struct stm32f4xx_uart_data_s stm32f4xx_uart4_data = STM32F4XX_UART4_DATA;
struct lt_serial_s           stm32f4xx_serial4;

int  stm32_spi2_init(void);
int  oled_register(void);
void stm32f4_serial_init(void);
void icm_40609d_register(void);
void spl06_spi_register(void);

void board_initialize(void)
{
    cpu_initialize();
    
    stm32f4xx_uart2_data.txd = &stm32f4xx_uart1_txd;
    stm32f4xx_uart2_data.rxd = &stm32f4xx_uart1_rxd;
    stm32f4_serial_register("ttyS1",&stm32f4xx_serial1,&stm32f4xx_uart1_data);
    
    stm32f4xx_uart4_data.txd = &stm32f4xx_uart2_txd;
    stm32f4xx_uart4_data.rxd = &stm32f4xx_uart2_rxd;
    stm32f4_serial_register("ttyS2",&stm32f4xx_serial2,&stm32f4xx_uart2_data);
    
    stm32f4xx_uart3_data.txd = &stm32f4xx_uart3_txd;
    stm32f4xx_uart3_data.rxd = &stm32f4xx_uart3_rxd;
    stm32f4_serial_register("ttyS3",&stm32f4xx_serial3,&stm32f4xx_uart3_data);
    
    stm32f4xx_uart4_data.txd = &stm32f4xx_uart4_txd;
    stm32f4xx_uart4_data.rxd = &stm32f4xx_uart4_rxd;
    stm32f4_serial_register("ttyS4",&stm32f4xx_serial4,&stm32f4xx_uart4_data);
    


    stm32f4xx_spi_register(0,&stm32f4xx_spi_bus1,&stm32f4xx_spi1);
    spi_adapter_attach_cs(&stm32f4xx_spi_bus1,stm32f4_spi1_cs_init,stm32f4_spi1_cs_take,stm32f4_spi1_cs_release);
    
    icm_40609d_register();
    spl06_spi_register();
}
