#include "device.h"
#include "device_types.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_tim.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"

#define PWM_PERIOD_NUM   2500

static int32_t stm32f4xx_pwm_init(struct lt_dev_s *dev)
{
	LL_TIM_InitTypeDef TIM_InitStruct = {0};
	LL_TIM_OC_InitTypeDef TIM_OC_InitStruct = {0};
	LL_TIM_BDTR_InitTypeDef TIM_BDTRInitStruct = {0};

	LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

	/* Peripheral clock enable */
	LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM5);

	TIM_InitStruct.Prescaler = 83;
	TIM_InitStruct.CounterMode = LL_TIM_COUNTERMODE_UP;
	TIM_InitStruct.Autoreload = PWM_PERIOD_NUM;
	TIM_InitStruct.ClockDivision = LL_TIM_CLOCKDIVISION_DIV1;
	TIM_InitStruct.RepetitionCounter = 0;
	LL_TIM_Init(TIM5, &TIM_InitStruct);
	LL_TIM_DisableARRPreload(TIM5);
	

	TIM_OC_InitStruct.OCMode = LL_TIM_OCMODE_PWM1;
	TIM_OC_InitStruct.OCState = LL_TIM_OCSTATE_ENABLE;
	TIM_OC_InitStruct.OCNState = LL_TIM_OCSTATE_DISABLE;
	TIM_OC_InitStruct.CompareValue = 1000;
	TIM_OC_InitStruct.OCPolarity = LL_TIM_OCPOLARITY_HIGH;
	TIM_OC_InitStruct.OCNPolarity = LL_TIM_OCPOLARITY_LOW;
	TIM_OC_InitStruct.OCIdleState = LL_TIM_OCIDLESTATE_LOW;
	TIM_OC_InitStruct.OCNIdleState = LL_TIM_OCIDLESTATE_HIGH;

	LL_TIM_OC_EnablePreload(TIM5, LL_TIM_CHANNEL_CH1);
	LL_TIM_OC_Init(TIM5, LL_TIM_CHANNEL_CH1, &TIM_OC_InitStruct);
	LL_TIM_OC_DisableFast(TIM5, LL_TIM_CHANNEL_CH1);
	
	LL_TIM_OC_EnablePreload(TIM5, LL_TIM_CHANNEL_CH2);
	LL_TIM_OC_Init(TIM5, LL_TIM_CHANNEL_CH2, &TIM_OC_InitStruct);
	LL_TIM_OC_DisableFast(TIM5, LL_TIM_CHANNEL_CH2);
	
	LL_TIM_OC_EnablePreload(TIM5, LL_TIM_CHANNEL_CH3);
	LL_TIM_OC_Init(TIM5, LL_TIM_CHANNEL_CH3, &TIM_OC_InitStruct);
	LL_TIM_OC_DisableFast(TIM5, LL_TIM_CHANNEL_CH3);
	
	LL_TIM_OC_EnablePreload(TIM5, LL_TIM_CHANNEL_CH4);
	LL_TIM_OC_Init(TIM5, LL_TIM_CHANNEL_CH4, &TIM_OC_InitStruct);
	LL_TIM_OC_DisableFast(TIM5, LL_TIM_CHANNEL_CH4);
	
	LL_TIM_SetTriggerOutput(TIM5, LL_TIM_TRGO_RESET);
	LL_TIM_DisableMasterSlaveMode(TIM5);
	TIM_BDTRInitStruct.OSSRState = LL_TIM_OSSR_DISABLE;
	TIM_BDTRInitStruct.OSSIState = LL_TIM_OSSI_DISABLE;
	TIM_BDTRInitStruct.LockLevel = LL_TIM_LOCKLEVEL_OFF;
	TIM_BDTRInitStruct.DeadTime = 0;
	TIM_BDTRInitStruct.BreakState = LL_TIM_BREAK_DISABLE;
	TIM_BDTRInitStruct.BreakPolarity = LL_TIM_BREAK_POLARITY_HIGH;
	TIM_BDTRInitStruct.AutomaticOutput = LL_TIM_AUTOMATICOUTPUT_DISABLE;
	LL_TIM_BDTR_Init(TIM5, &TIM_BDTRInitStruct);

	LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
	
	/**TIM1 GPIO Configuration  
	PA0   ------> TIM5_CH1
	PA1   ------> TIM5_CH2
	PA2   ------> TIM5_CH3
	PA3   ------> TIM5_CH4 
	*/
	GPIO_InitStruct.Pin = LL_GPIO_PIN_0|LL_GPIO_PIN_1|LL_GPIO_PIN_2|LL_GPIO_PIN_3;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_DOWN;
	GPIO_InitStruct.Alternate = LL_GPIO_AF_2;
	LL_GPIO_Init(GPIOA, &GPIO_InitStruct);
  
	return 0;
}

static int32_t stm32f4xx_pwm_open(struct lt_dev_s *dev,uint16_t flag)
{
	LL_TIM_EnableCounter(TIM5);
	LL_TIM_CC_EnableChannel(TIM5,LL_TIM_CHANNEL_CH1);
	LL_TIM_CC_EnableChannel(TIM5,LL_TIM_CHANNEL_CH2);
	LL_TIM_CC_EnableChannel(TIM5,LL_TIM_CHANNEL_CH3);
	LL_TIM_CC_EnableChannel(TIM5,LL_TIM_CHANNEL_CH4);
	LL_TIM_EnableAllOutputs(TIM5);
	return 0;
}

static int32_t stm32f4xx_pwm_write(struct lt_dev_s *dev, const void *buffer, int32_t buflen,int32_t pos)
{
	int32_t i;
	uint32_t dutycycle[4];
	struct pwm_data_s *motor = (struct pwm_data_s *)buffer;
	
	if(buflen != sizeof(struct pwm_data_s)){
		return -1;
	}
	
	for(i = 0;i < 4;i++){
		dutycycle[i] = (uint32_t)(motor->duty_cycle[i] * (float)PWM_PERIOD_NUM + 0.5f) ;
	}
	
	LL_TIM_OC_SetCompareCH1(TIM5,dutycycle[0]);
	LL_TIM_OC_SetCompareCH2(TIM5,dutycycle[1]);
	LL_TIM_OC_SetCompareCH3(TIM5,dutycycle[2]);
	LL_TIM_OC_SetCompareCH4(TIM5,dutycycle[3]);
	
	return buflen;
}


struct lt_dev_s stm32f4xx_pwm_dev;

int32_t stm32f4xx_pwm_register(void)
{
	stm32f4xx_pwm_dev.init  = stm32f4xx_pwm_init;
	stm32f4xx_pwm_dev.open  = stm32f4xx_pwm_open;
	stm32f4xx_pwm_dev.write = stm32f4xx_pwm_write;
	
	lt_dev_register(&stm32f4xx_pwm_dev,"pwm",O_WRONLY);
	return 0;
}
