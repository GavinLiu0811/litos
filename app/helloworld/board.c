#include "stm32f4xx_ll_rcc.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_system.h"
#include "stm32f4xx_ll_utils.h"
#include "stm32f4xx_ll_pwr.h"
#include "stm32f4xx.h"

#include "drv_spi_stm32f4xx.h"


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

struct stm32f4xx_gpio_s        stm32f4xx_spi1_miso = STM32F4XX_SPI1_MISO_PIN1;
struct stm32f4xx_gpio_s        stm32f4xx_spi1_mosi = STM32F4XX_SPI1_MOSI_PIN1;
struct stm32f4xx_gpio_s        stm32f4xx_spi1_sck = STM32F4XX_SPI1_SCK_PIN1;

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


int stm32_spi2_init(void);
int oled_register(void);
void stm32f4_serial_init(void);
void icm_40609d_register(void);
void spl06_spi_register(void);

void board_initialize(void)
{
    cpu_initialize();
    //oled_register();
    stm32f4_serial_init();
    
    stm32f4xx_spi_register(0,&stm32f4xx_spi_bus1,&stm32f4xx_spi1);
    icm_40609d_register();
    spl06_spi_register();
    
}
