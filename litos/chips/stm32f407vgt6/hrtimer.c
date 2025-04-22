#include "device.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_tim.h"
#include "stm32f4xx_ll_bus.h"
#include "hrtimer.h"


volatile unsigned int  hrt_hours;
volatile unsigned int  hrt_sec_offset = 0;

void hrtimer_init(void)
{	
  LL_TIM_InitTypeDef TIM_InitStruct = {0};
  LL_TIM_OC_InitTypeDef TIM_OC_InitStruct = {0};

  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM2);

  NVIC_SetPriority(TIM2_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(),6, 0));
  NVIC_EnableIRQ(TIM2_IRQn);

  TIM_InitStruct.Prescaler = 8399;
  TIM_InitStruct.CounterMode = LL_TIM_COUNTERMODE_UP;
  TIM_InitStruct.Autoreload = 36000000;
  TIM_InitStruct.ClockDivision = LL_TIM_CLOCKDIVISION_DIV1;
  LL_TIM_Init(TIM2, &TIM_InitStruct);
  LL_TIM_DisableARRPreload(TIM2);
  LL_TIM_SetClockSource(TIM2, LL_TIM_CLOCKSOURCE_INTERNAL);
  TIM_OC_InitStruct.OCMode = LL_TIM_OCMODE_FROZEN;
  TIM_OC_InitStruct.OCState = LL_TIM_OCSTATE_DISABLE;
  TIM_OC_InitStruct.OCNState = LL_TIM_OCSTATE_DISABLE;
  TIM_OC_InitStruct.CompareValue = 0;
  TIM_OC_InitStruct.OCPolarity = LL_TIM_OCPOLARITY_HIGH;
  LL_TIM_OC_Init(TIM2, LL_TIM_CHANNEL_CH1, &TIM_OC_InitStruct);
  LL_TIM_OC_DisableFast(TIM2, LL_TIM_CHANNEL_CH1);
  LL_TIM_SetTriggerOutput(TIM2, LL_TIM_TRGO_RESET);
  LL_TIM_DisableMasterSlaveMode(TIM2);

  hrt_hours = 0;

  LL_TIM_ClearFlag_UPDATE(TIM2);
  LL_TIM_SetCounter(TIM2,0);
  LL_TIM_EnableIT_UPDATE(TIM2);
  LL_TIM_EnableCounter(TIM2);
}


void hrtimer_set_sec_offset(unsigned int sec)
{   
    hrt_sec_offset = sec;
}


unsigned int hrtimer_get_sec_offset(void)
{   
    return hrt_sec_offset;
}


struct timeval hrtimer_get_time(void)
{
    struct timeval tv;

    uint32_t now_sec = TIM2->CNT;
    uint32_t now_hour = hrt_hours;
    tv.tv_sec  = now_hour * 3600  + now_sec / 10000;
    tv.tv_msec = (now_sec % 10000) * 100;

    if(now_hour != hrt_hours){
        now_hour   = hrt_hours;
        tv.tv_sec  = now_hour * 3600  + now_sec / 10000;
        tv.tv_msec = (now_sec % 10000) * 100;
    }

    tv.tv_sec += hrt_sec_offset;

    return tv;
}

struct dateval hrtimer_get_date(void)
{
    struct timeval time = hrtimer_get_time();
    return hrtimer_time_to_date(time);
}

void mdelay(uint32_t ms)
{
    volatile int i,j;
    for(i = 0;i < ms;i++){
        for(j = 0;j < 4200;j++);
    }
}

void TIM2_IRQHandler(void)
{
	if(LL_TIM_IsActiveFlag_UPDATE(TIM2)){
        LL_TIM_ClearFlag_UPDATE(TIM2); 
        hrt_hours++;
    } 
}

struct dateval hrtimer_time_to_date(struct timeval tv)
{
    struct dateval ret;

    long timestamp = tv.tv_sec;
    long seconds_per_day = 86400;
    long seconds_per_hour = 3600;
    long seconds_per_minute = 60;
    long year_length = 365 * seconds_per_day;
    long leap_year_length = 366 * seconds_per_day;

    ret.year = 1970;
    long year_length_current = year_length;
    while (timestamp >= (ret.year % 4 == 0 && (ret.year % 100 != 0 || ret.year % 400 == 0) ? leap_year_length : year_length_current)) {
        if (ret.year % 4 == 0 && (ret.year % 100 != 0 || ret.year % 400 == 0))
            timestamp -= leap_year_length;
        else
            timestamp -= year_length_current;
        ret.year++;
        year_length_current = ret.year % 4 == 0 && (ret.year % 100 != 0 || ret.year % 400 == 0) ? leap_year_length : year_length;
    }

    int month_days[] = {31, ret.year % 4 == 0 && (ret.year % 100 != 0 || ret.year % 400 == 0) ? 29 : 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    ret.month = 0;
    while (timestamp >= month_days[ret.month] * seconds_per_day) {
        timestamp -= month_days[ret.month] * seconds_per_day;
        ret.month++;
    }

    ret.month += 1;
    ret.day  = timestamp / seconds_per_day + 1;
    ret.hour = timestamp / seconds_per_hour % 24;
    ret.min  = timestamp / seconds_per_minute % 60;
    ret.sec  = timestamp % 60;

    return ret;
}

static unsigned int mon_yday[2][12] = {
    {0,31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334},
    {0,31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335},
};

static int isleap(int year)
{
    return (year) % 4 == 0 && ((year) % 100 != 0 || (year) % 400 == 0);
}

struct timeval hrtimer_date_to_time(struct dateval date)
{
    struct timeval result;
    int i =0;

    result.tv_sec = (date.year - 1970) * 365 * 24 * 3600 + \
                    (mon_yday[isleap(date.year)][date.month-1] + date.day - 1) * 24 * 3600 +
    date.hour * 3600 + date.min * 60 + date.sec;
 
    for(i=1970; i < date.year; i++){
        if(isleap(i)){
            result.tv_sec += 24 * 3600;
        }
    }
    result.tv_msec = 0;

    return result;
}


#include "FreeRTOSConfig.h"
#if configGENERATE_RUN_TIME_STATS == 1
static unsigned long cpu_usage_counter;

void configureTimerForRunTimeStats(void)
{
  LL_TIM_InitTypeDef TIM_InitStruct = {0};
  LL_TIM_OC_InitTypeDef TIM_OC_InitStruct = {0};

  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM3);

  NVIC_SetPriority(TIM3_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(),14, 0));
  NVIC_EnableIRQ(TIM3_IRQn);

  TIM_InitStruct.Prescaler = 8399;
  TIM_InitStruct.CounterMode = LL_TIM_COUNTERMODE_UP;
  TIM_InitStruct.Autoreload = 65530;
  TIM_InitStruct.ClockDivision = LL_TIM_CLOCKDIVISION_DIV1;
  LL_TIM_Init(TIM3, &TIM_InitStruct);
  LL_TIM_DisableARRPreload(TIM3);
  LL_TIM_SetClockSource(TIM3, LL_TIM_CLOCKSOURCE_INTERNAL);
  TIM_OC_InitStruct.OCMode = LL_TIM_OCMODE_FROZEN;
  TIM_OC_InitStruct.OCState = LL_TIM_OCSTATE_DISABLE;
  TIM_OC_InitStruct.OCNState = LL_TIM_OCSTATE_DISABLE;
  TIM_OC_InitStruct.CompareValue = 0;
  TIM_OC_InitStruct.OCPolarity = LL_TIM_OCPOLARITY_HIGH;
  LL_TIM_OC_Init(TIM3, LL_TIM_CHANNEL_CH1, &TIM_OC_InitStruct);
  LL_TIM_OC_DisableFast(TIM3, LL_TIM_CHANNEL_CH1);
  LL_TIM_SetTriggerOutput(TIM3, LL_TIM_TRGO_RESET);
  LL_TIM_DisableMasterSlaveMode(TIM3);

  LL_TIM_ClearFlag_UPDATE(TIM3);
  LL_TIM_EnableIT_UPDATE(TIM3);

  LL_TIM_EnableCounter(TIM3);

  cpu_usage_counter = 0;
}

unsigned long getRunTimeCounterValue(void)
{
    return cpu_usage_counter + TIM3->CNT;
}

void TIM3_IRQHandler(void)
{
	if(LL_TIM_IsActiveFlag_UPDATE(TIM3)){
        LL_TIM_ClearFlag_UPDATE(TIM3); 
        cpu_usage_counter+=65530;
    } 
}

#endif
