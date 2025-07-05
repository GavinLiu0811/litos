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

void bdelay(unsigned int x)
{
    volatile int i = 0;
    volatile int j = 0;
    for(j = 0; i < x; j++){
        for(i = 0; i < 10000; i++);
    }
}

void test(void)
{
  LL_GPIO_InitTypeDef gpio_init = {0};

  LL_AHB4_GRP1_EnableClock(LL_AHB4_GRP1_PERIPH_GPIOE);

  gpio_init.Pin        = LL_GPIO_PIN_2;
  gpio_init.Mode       = LL_GPIO_MODE_OUTPUT;
  gpio_init.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  gpio_init.Pull       = LL_GPIO_PULL_UP;
  gpio_init.Speed      = LL_GPIO_SPEED_FREQ_LOW;

  LL_GPIO_Init(GPIOE, &gpio_init);

  gpio_init.Pin        = LL_GPIO_PIN_3;
  gpio_init.Mode       = LL_GPIO_MODE_OUTPUT;
  gpio_init.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;
  gpio_init.Pull       = LL_GPIO_PULL_UP;
  gpio_init.Speed      = LL_GPIO_SPEED_FREQ_LOW;

  LL_GPIO_Init(GPIOE, &gpio_init);

  gpio_init.Pin        = LL_GPIO_PIN_4;
  gpio_init.Mode       = LL_GPIO_MODE_OUTPUT;
  gpio_init.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;
  gpio_init.Pull       = LL_GPIO_PULL_UP;
  gpio_init.Speed      = LL_GPIO_SPEED_FREQ_LOW;

  LL_GPIO_Init(GPIOE, &gpio_init);

  int i = 0;

  while(1){
    i++;

    if(i < 100){
        LL_GPIO_SetOutputPin(GPIOE, LL_GPIO_PIN_2);
    }else{
        LL_GPIO_ResetOutputPin(GPIOE, LL_GPIO_PIN_2);
    }

    if(i < 200){
        LL_GPIO_SetOutputPin(GPIOE, LL_GPIO_PIN_3);
    }else{
        LL_GPIO_ResetOutputPin(GPIOE, LL_GPIO_PIN_3);
    }

    if(i < 300){
        LL_GPIO_SetOutputPin(GPIOE, LL_GPIO_PIN_4);
    }else{
        LL_GPIO_ResetOutputPin(GPIOE, LL_GPIO_PIN_4);
    }

    if(i > 500){
      i=0;
    }
    bdelay(10);
  }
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

int stm32h7_gpio_register(void);

void board_initialize(void)
{
    lt_dev_init();
    // spi_init();
    // i2c_init();

    stm32h7_gpio_register();
}
