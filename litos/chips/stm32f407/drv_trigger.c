#include "device.h"
#include "device_types.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_system.h"
#include "stm32f4xx_ll_exti.h"
#include "stm32f4xx_ll_gpio.h"


sem_t trigger_sem; 
int   signal_source = 0;

static int stm32f4xx_trigger_init(struct hal_dev_s *dev)
{
  LL_EXTI_InitTypeDef EXTI_InitStruct = {0};
  /**/
  LL_SYSCFG_SetEXTISource(LL_SYSCFG_EXTI_PORTC, LL_SYSCFG_EXTI_LINE8);

  /**/
  LL_SYSCFG_SetEXTISource(LL_SYSCFG_EXTI_PORTC, LL_SYSCFG_EXTI_LINE9);

  /**/
  EXTI_InitStruct.Line_0_31    = LL_EXTI_LINE_8;
  EXTI_InitStruct.LineCommand  = ENABLE;
  EXTI_InitStruct.Mode         = LL_EXTI_MODE_IT;
  EXTI_InitStruct.Trigger      = LL_EXTI_TRIGGER_FALLING;
  LL_EXTI_Init(&EXTI_InitStruct);

  /**/
  EXTI_InitStruct.Line_0_31    = LL_EXTI_LINE_9;
  EXTI_InitStruct.LineCommand  = ENABLE;
  EXTI_InitStruct.Mode         = LL_EXTI_MODE_IT;
  EXTI_InitStruct.Trigger      = LL_EXTI_TRIGGER_FALLING;
  LL_EXTI_Init(&EXTI_InitStruct);

  /**/
  LL_GPIO_SetPinPull(GPIOC, LL_GPIO_PIN_8, LL_GPIO_PULL_NO);

  /**/
  LL_GPIO_SetPinPull(GPIOC, LL_GPIO_PIN_9, LL_GPIO_PULL_NO);

  /**/
  LL_GPIO_SetPinMode(GPIOC, LL_GPIO_PIN_8, LL_GPIO_MODE_INPUT);

  /**/
  LL_GPIO_SetPinMode(GPIOC, LL_GPIO_PIN_9, LL_GPIO_MODE_INPUT);
  

  trigger_sem = lt_semaphore_create(1);

	return 0;
}

static int stm32f4xx_trigger_open(struct hal_dev_s *dev,uint16_t flag)
{
    NVIC_SetPriority(EXTI9_5_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(),5, 0));
    NVIC_EnableIRQ(EXTI9_5_IRQn);

	return 0;
}


int32_t  stm32f4xx_trigger_ioctl(struct lt_dev_s *dev, uint32_t cmd, void *args)
{
    int *signal = args;
    if(cmd == IO_CMD_USR1){
        if(lt_semaphore_wait(trigger_sem, 1000000000) == LT_OK){
            *signal = signal_source;
            return sizeof(int);
        }
    }
    return -1;
}

struct lt_dev_s stm32f4xx_trigger_dev;

int stm32f4xx_trigger_register(void)
{
	stm32f4xx_trigger_dev.init  = stm32f4xx_trigger_init;
  stm32f4xx_trigger_dev.open  = stm32f4xx_trigger_open;
  stm32f4xx_trigger_dev.ioctl = stm32f4xx_trigger_ioctl;

	lt_dev_register(&stm32f4xx_trigger_dev,"laser trigger",O_RDWR);
	return 0;
}


void EXTI9_5_IRQHandler(void)
{

  if (LL_EXTI_IsActiveFlag_0_31(LL_EXTI_LINE_8) != RESET)
  {
    LL_EXTI_ClearFlag_0_31(LL_EXTI_LINE_8);
    signal_source = 1;
    lt_semaphore_release(trigger_sem);
  }
  
  if (LL_EXTI_IsActiveFlag_0_31(LL_EXTI_LINE_9) != RESET)
  {
    LL_EXTI_ClearFlag_0_31(LL_EXTI_LINE_9);
    signal_source = 2;
    lt_semaphore_release(trigger_sem);
  }
}


