/**
 * @file    drv_pwm2.c
 * @brief   STM32F405 PWM 驱动（扩展版），支持 TIM5（4路）+ TIM8（2路）共 6 路 PWM
 * @author  Auto-generated
 * @date    2025-05-01
 *
 * 引脚映射:
 * - PA0~PA3: TIM5_CH1~CH4 (21KHz)
 * - PC6~PC7: TIM8_CH1~CH2 (400Hz)
 * - PB0: 使能控制引脚
 *
 * ChangeLog:
 * - 初始版本
 */

#include "device.h"
#include "device_types.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_tim.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"

/**
 * @brief  PWM 设备初始化，配置 TIM5 和 TIM8 输出 6 路 PWM
 * @param[in] dev  设备对象指针
 * @retval 0  初始化成功
 */
static int32_t stm32f4xx_pwm_init(struct lt_dev_s *dev)
{
	LL_TIM_InitTypeDef      TIM_InitStruct = {0};
	LL_TIM_OC_InitTypeDef   TIM_OC_InitStruct = {0};
	LL_TIM_BDTR_InitTypeDef TIM_BDTRInitStruct = {0};

	LL_GPIO_InitTypeDef     GPIO_InitStruct = {0};

	/* 使能外设时钟 */
	LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM5);
	LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_TIM8);

	TIM_InitStruct.RepetitionCounter = 0;
	TIM_InitStruct.ClockDivision     = LL_TIM_CLOCKDIVISION_DIV1;
	TIM_InitStruct.CounterMode       = LL_TIM_COUNTERMODE_UP;

	/* TIM5: 84M / 4 = 21MHz, 21MHz / 1000 = 21KHz */
	TIM_InitStruct.Prescaler     = 3;
	TIM_InitStruct.Autoreload    = 1000;
	LL_TIM_Init(TIM5, &TIM_InitStruct);
	LL_TIM_DisableARRPreload(TIM5);

	/* TIM8: 168M / 168 = 1MHz, 1MHz / 2500 = 400Hz */
	TIM_InitStruct.Prescaler     = 167;
	TIM_InitStruct.Autoreload    = 2500;
	LL_TIM_Init(TIM8, &TIM_InitStruct);
	LL_TIM_DisableARRPreload(TIM8);

	TIM_OC_InitStruct.OCMode       = LL_TIM_OCMODE_PWM1;
	TIM_OC_InitStruct.OCState      = LL_TIM_OCSTATE_DISABLE;
	TIM_OC_InitStruct.OCNState     = LL_TIM_OCSTATE_DISABLE;
	TIM_OC_InitStruct.CompareValue = 0;
	TIM_OC_InitStruct.OCPolarity   = LL_TIM_OCPOLARITY_HIGH;
	TIM_OC_InitStruct.OCNPolarity  = LL_TIM_OCPOLARITY_HIGH;
	TIM_OC_InitStruct.OCIdleState  = LL_TIM_OCIDLESTATE_LOW;
	TIM_OC_InitStruct.OCNIdleState = LL_TIM_OCIDLESTATE_LOW;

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

	LL_TIM_OC_EnablePreload(TIM8, LL_TIM_CHANNEL_CH1);
	LL_TIM_OC_Init(TIM8, LL_TIM_CHANNEL_CH1, &TIM_OC_InitStruct);
	LL_TIM_OC_DisableFast(TIM8, LL_TIM_CHANNEL_CH1);

	LL_TIM_OC_EnablePreload(TIM8, LL_TIM_CHANNEL_CH2);
	LL_TIM_OC_Init(TIM8, LL_TIM_CHANNEL_CH2, &TIM_OC_InitStruct);
	LL_TIM_OC_DisableFast(TIM8, LL_TIM_CHANNEL_CH2);

	TIM_BDTRInitStruct.OSSRState  = LL_TIM_OSSR_DISABLE;
	TIM_BDTRInitStruct.OSSIState  = LL_TIM_OSSI_DISABLE;
	TIM_BDTRInitStruct.LockLevel  = LL_TIM_LOCKLEVEL_OFF;
	TIM_BDTRInitStruct.DeadTime   = 0;
	TIM_BDTRInitStruct.BreakState = LL_TIM_BREAK_DISABLE;
	TIM_BDTRInitStruct.BreakPolarity   = LL_TIM_BREAK_POLARITY_HIGH;
	TIM_BDTRInitStruct.AutomaticOutput = LL_TIM_AUTOMATICOUTPUT_DISABLE;
	LL_TIM_SetTriggerOutput(TIM5, LL_TIM_TRGO_RESET);
	LL_TIM_DisableMasterSlaveMode(TIM5);
	LL_TIM_BDTR_Init(TIM5, &TIM_BDTRInitStruct);

	LL_TIM_SetTriggerOutput(TIM8, LL_TIM_TRGO_RESET);
	LL_TIM_DisableMasterSlaveMode(TIM8);
	LL_TIM_BDTR_Init(TIM8, &TIM_BDTRInitStruct);

	/**TIM5 GPIO Configuration
	PA0   ------> TIM5_CH1
	PA1   ------> TIM5_CH2
	PA2   ------> TIM5_CH3
	PA3   ------> TIM5_CH4
	*/
	LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
	GPIO_InitStruct.Pin   = LL_GPIO_PIN_0|LL_GPIO_PIN_1|LL_GPIO_PIN_2|LL_GPIO_PIN_3;
	GPIO_InitStruct.Mode  = LL_GPIO_MODE_ALTERNATE;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.Pull  = LL_GPIO_PULL_DOWN;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Alternate  = LL_GPIO_AF_2;
	LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	/**TIM8 GPIO Configuration
	PC6   ------> TIM8_CH1
	PC7   ------> TIM8_CH2
	*/
	LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOC);
	GPIO_InitStruct.Pin   = LL_GPIO_PIN_6|LL_GPIO_PIN_7;
	GPIO_InitStruct.Mode  = LL_GPIO_MODE_ALTERNATE;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.Pull  = LL_GPIO_PULL_DOWN;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Alternate  = LL_GPIO_AF_3;
	LL_GPIO_Init(GPIOC, &GPIO_InitStruct);

	LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOB);
	GPIO_InitStruct.Pin   = LL_GPIO_PIN_0;
	GPIO_InitStruct.Mode  = LL_GPIO_MODE_OUTPUT;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	GPIO_InitStruct.Pull  = LL_GPIO_PULL_DOWN;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
	LL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	LL_GPIO_SetOutputPin(GPIOB,LL_GPIO_PIN_0);

	return 0;
}

/**
 * @brief  打开 PWM 设备，启动 TIM5 和 TIM8 计数器及所有通道
 * @param[in] dev   设备对象指针
 * @param[in] flag  打开标志
 * @retval 0  成功
 */
static int32_t stm32f4xx_pwm_open(struct lt_dev_s *dev,uint16_t flag)
{
	LL_TIM_EnableCounter(TIM5);
	LL_TIM_CC_EnableChannel(TIM5,LL_TIM_CHANNEL_CH1);
	LL_TIM_CC_EnableChannel(TIM5,LL_TIM_CHANNEL_CH2);
	LL_TIM_CC_EnableChannel(TIM5,LL_TIM_CHANNEL_CH3);
	LL_TIM_CC_EnableChannel(TIM5,LL_TIM_CHANNEL_CH4);
	LL_TIM_EnableAllOutputs(TIM5);

	LL_TIM_EnableCounter(TIM8);
	LL_TIM_CC_EnableChannel(TIM8,LL_TIM_CHANNEL_CH1);
	LL_TIM_CC_EnableChannel(TIM8,LL_TIM_CHANNEL_CH2);
	LL_TIM_EnableAllOutputs(TIM8);
	return 0;
}

/**
 * @brief  设置 6 路 PWM 占空比（TIM5 CH1~4 + TIM8 CH1~2）
 * @param[in] dev     设备对象指针
 * @param[in] buffer  包含 pwm_data_s 结构的数据
 * @param[in] buflen  缓冲区大小
 * @param[in] pos     写入位置（未使用）
 * @return    buflen  写入成功
 * @retval -1         参数错误
 */
static int32_t stm32f4xx_pwm_write(struct lt_dev_s *dev, const void *buffer, int32_t buflen,int32_t pos)
{
	int32_t i;
	uint32_t dutycycle[6];
	struct pwm_data_s *motor = (struct pwm_data_s *)buffer;

	if(buflen != sizeof(struct pwm_data_s)){
		return -1;
	}

	for(i = 0;i < 4;i++){
		dutycycle[i] = (uint32_t)(motor->duty_cycle[i] * 1000.f) ;
	}

	dutycycle[4] = (uint32_t)(motor->duty_cycle[4] * 2500.f) ;
	dutycycle[5] = (uint32_t)(motor->duty_cycle[5] * 2500.f) ;

	LL_TIM_OC_SetCompareCH1(TIM5,dutycycle[0]);
	LL_TIM_OC_SetCompareCH2(TIM5,dutycycle[1]);
	LL_TIM_OC_SetCompareCH3(TIM5,dutycycle[2]);
	LL_TIM_OC_SetCompareCH4(TIM5,dutycycle[3]);
	LL_TIM_OC_SetCompareCH1(TIM8,dutycycle[4]);
	LL_TIM_OC_SetCompareCH2(TIM8,dutycycle[5]);

	return buflen;
}


/** @brief PWM 设备实例 */
struct lt_dev_s stm32f4xx_pwm_dev;

/**
 * @brief  注册 PWM 设备到 LiteOS 设备框架
 * @retval 0  注册成功
 */
int32_t stm32f4xx_pwm_register(void)
{
	stm32f4xx_pwm_dev.init  = stm32f4xx_pwm_init;
	stm32f4xx_pwm_dev.open  = stm32f4xx_pwm_open;
	stm32f4xx_pwm_dev.write = stm32f4xx_pwm_write;

	lt_dev_register(&stm32f4xx_pwm_dev,"pwm",O_WRONLY);
	return 0;
}
