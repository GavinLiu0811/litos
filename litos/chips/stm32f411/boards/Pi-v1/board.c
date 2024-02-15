#include "stm32f4xx_ll_rcc.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_system.h"
#include "stm32f4xx_ll_utils.h"
#include "stm32f4xx_ll_pwr.h"
#include "stm32f4xx.h"

#include "drv_spi.h"
#include "drv_serial.h"
#include "drv_i2c.h"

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
  LL_FLASH_SetLatency(LL_FLASH_LATENCY_3);
  while(LL_FLASH_GetLatency()!= LL_FLASH_LATENCY_3)
  {
  }
  LL_PWR_SetRegulVoltageScaling(LL_PWR_REGU_VOLTAGE_SCALE1);
  LL_RCC_HSI_SetCalibTrimming(16);
  LL_RCC_HSI_Enable();

    /* Wait till HSI is ready */
  while(LL_RCC_HSI_IsReady() != 1)
  {

  }
  LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_HSI, LL_RCC_PLLM_DIV_16, 200, LL_RCC_PLLP_DIV_2);
  LL_RCC_PLL_Enable();

    /* Wait till PLL is ready */
  while(LL_RCC_PLL_IsReady() != 1)
  {

  }
  LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
  LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_2);
  LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_1);
  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL);

    /* Wait till System clock is ready */
  while(LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL)
  {

  }
  LL_Init1msTick(100000000);
  LL_SetSystemCoreClock(100000000);
  LL_RCC_SetTIMPrescaler(LL_RCC_TIM_PRESCALER_TWICE);
}

void cpu_initialize(void)
{
    NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
    
    LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);
    
    SystemClock_Config();
}
    

struct stm32f4xx_gpio_s        stm32f4xx_spi2_miso = STM32F4XX_SPI2_MISO_PIN1;
struct stm32f4xx_gpio_s        stm32f4xx_spi2_mosi = STM32F4XX_SPI2_MOSI_PIN1;
struct stm32f4xx_gpio_s        stm32f4xx_spi2_sck  = STM32F4XX_SPI2_SCK_PIN1;

void stm32f4_spi2_cs_init(void)
{
  LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

  LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOB);

  GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
  GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;

  GPIO_InitStruct.Pin = LL_GPIO_PIN_12;
  LL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_12);
}

void stm32f4_spi2_cs_take(int32_t id)
{
	if(id == 1){
    LL_GPIO_ResetOutputPin(GPIOB, LL_GPIO_PIN_12);
	}
	
}

void stm32f4_spi2_cs_release(int32_t id)
{
	if(id == 1){
    LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_12);
	}
}

struct stm32f4xx_spi_adapter_s stm32f4xx_spi2 = STM32F4XX_SPI2_DATA;
struct lt_spi_adapter_s stm32f4xx_spi_bus2;


/***************   serial config   *************/

struct stm32f4xx_gpio_s      stm32f4xx_uart2_txd  = STM32F4XX_UART2_TXD_PIN2;
struct stm32f4xx_gpio_s      stm32f4xx_uart2_rxd  = STM32F4XX_UART2_RXD_PIN2;
struct stm32f4xx_uart_data_s stm32f4xx_uart2_data = STM32F4XX_UART2_DATA;
struct lt_serial_s           stm32f4xx_serial2;

struct stm32f4xx_dma_data_s  stm32f4xx_uart2_dma_tx = STM32F4XX_UART2_TX_DMA16;
struct stm32f4xx_dma_data_s  stm32f4xx_uart2_dma_rx = STM32F4XX_UART2_RX_DMA15;

void mpu6000_register(void);
void icm40607_register(void);
void lsm303d_register(void);
int32_t  ist8310_register(void);
int32_t  spl06_spi_register(void);
int32_t  actuator_pwm_register(void);
int32_t  motor_pwm_register(void);
int32_t  flash_dev_register(void);
int32_t  bmp280_register(void);
int32_t  stm32f4xx_gpio_register(void);
int32_t  stm32f4xx_encoder_register(void);

void board_initialize(void)
{
    cpu_initialize();
    
    stm32f4xx_uart2_data.txd = &stm32f4xx_uart2_txd;
    stm32f4xx_uart2_data.rxd = &stm32f4xx_uart2_rxd;
    stm32f4xx_uart2_data.dma_tx = &stm32f4xx_uart2_dma_tx;
    stm32f4xx_uart2_data.dma_rx = &stm32f4xx_uart2_dma_rx;
    stm32f4_serial_register("ttyS1",&stm32f4xx_serial2,&stm32f4xx_uart2_data,LT_DEVICE_FLAG_INT_RX | LT_DEVICE_FLAG_INT_TX | LT_DEVICE_FLAG_DMA_TX | LT_DEVICE_FLAG_DMA_RX | O_RDWR);
    
    stm32f4xx_spi2.mosi       = &stm32f4xx_spi2_mosi, 
    stm32f4xx_spi2.miso       = &stm32f4xx_spi2_miso,
    stm32f4xx_spi2.sck        = &stm32f4xx_spi2_sck, 
    stm32f4xx_spi_register(1,&stm32f4xx_spi_bus2,&stm32f4xx_spi2);
    spi_adapter_attach_cs(&stm32f4xx_spi_bus2,stm32f4_spi2_cs_init,stm32f4_spi2_cs_take,stm32f4_spi2_cs_release);
    
    icm40607_register();
    actuator_pwm_register();
    motor_pwm_register();
    flash_dev_register();
    stm32f4xx_gpio_register();
    stm32f4xx_encoder_register();
}
