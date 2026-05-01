/**
 * @file    hrtimer.c
 * @brief   高精度定时器驱动实现，基于 TIM2 提供系统时间基准
 * @author  Auto-generated
 * @date    2025-05-01
 *
 * 设计说明:
 * - TIM2 时钟 84MHz，预分频 8400 → 10KHz 计数频率
 * - 自动重载值 3600000 → 每 360 秒溢出一次
 * - 每次溢出触发更新中断，hrt_hours 累加（单位：0.1h）
 * - 时间分辨率 100μs
 *
 * ChangeLog:
 * - 初始版本
 */

#include "device.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_tim.h"
#include "stm32f4xx_ll_bus.h"
#include "hrtimer.h"

/** @brief TIM2 溢出次数计数（每溢出一次约 360 秒） */
volatile unsigned int  hrt_hours;

/** @brief 时间偏移量（秒），用于校准 RTC 时间 */
volatile unsigned int  hrt_sec_offset = 0;

/**
 * @brief  初始化高精度定时器 TIM2
 * @note   配置 TIM2 以 100μs 为单位的计数，每 360s 产生更新中断
 */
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

/**
 * @brief  设置时间偏移量
 * @param[in] sec  偏移秒数（通常来自 RTC 或其他时间源）
 */
void hrtimer_set_sec_offset(unsigned int sec)
{
    hrt_sec_offset = sec;
}

/**
 * @brief  获取时间偏移量
 * @return 偏移秒数
 */
unsigned int hrtimer_get_sec_offset(void)
{
    return hrt_sec_offset;
}

/**
 * @brief  获取当前时间（基于 TIM2 计数 + 溢出次数 + 时间偏移）
 * @return timeval 结构体
 * @note   包含防竞争检测处理（hrt_hours 可能在读取过程中变更）
 */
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

/**
 * @brief  获取当前微秒时间戳
 * @return 微秒级时间戳（基于 hrtimer_get_time）
 */
unsigned long long  hrtimer_get_us(void)
{
    unsigned long long ret;
    struct timeval now = hrtimer_get_time();

    ret = now.tv_sec * 1000000 + now.tv_msec;
    return ret;
}

/**
 * @brief  获取当前日期时间
 * @return dateval 结构体
 */
struct dateval hrtimer_get_date(void)
{
    struct timeval time = hrtimer_get_time();
    return hrtimer_time_to_date(time);
}

/**
 * @brief  毫秒级忙等待延时
 * @param[in] ms  延时毫秒数
 * @note   通过空循环实现，精度依赖于 CPU 主频
 */
void mdelay(uint32_t ms)
{
    volatile int i,j;
    for(i = 0;i < ms;i++){
        for(j = 0;j < 4200;j++);
    }
}

/**
 * @brief  TIM2 更新中断处理函数
 * @note   每次 TIM2 计数器溢出时触发，累加 hrt_hours
 */
void TIM2_IRQHandler(void)
{
	if(LL_TIM_IsActiveFlag_UPDATE(TIM2)){
        LL_TIM_ClearFlag_UPDATE(TIM2);
        hrt_hours++;
    }
}

/** @brief 平年/闰年每月累计天数表（用于日期计算） */
static unsigned int mon_yday[2][12] = {
    {0,31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334},
    {0,31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335},
};

/**
 * @brief  判断是否为闰年
 * @param[in] year  年份
 * @retval 1  是闰年
 * @retval 0  不是闰年
 */
static int isleap(int year)
{
    return (year) % 4 == 0 && ((year) % 100 != 0 || (year) % 400 == 0);
}

/**
 * @brief  将时间值（秒）转换为日期值
 * @param[in] tv  时间值
 * @return dateval 结构体
 * @note   从 1970-01-01 00:00:00 开始计算
 */
struct dateval hrtimer_time_to_date(struct timeval tv)
{
    struct dateval ret;
    long timestamp = tv.tv_sec;

    /* 1. 计算年份 */
    ret.year = 1970;
    while (1) {
        int days_in_year = isleap(ret.year) ? 366 : 365;
        if (timestamp >= days_in_year * 86400) {
            timestamp -= days_in_year * 86400;
            ret.year++;
        } else {
            break;
        }
    }

    /* 2. 计算月份 */
    static const int month_days[2][12] = {
        {31,28,31,30,31,30,31,31,30,31,30,31},
        {31,29,31,30,31,30,31,31,30,31,30,31}
    };
    int leap = isleap(ret.year);
    ret.month = 0;
    while (ret.month < 12 && timestamp >= month_days[leap][ret.month] * 86400) {
        timestamp -= month_days[leap][ret.month] * 86400;
        ret.month++;
    }
    ret.month += 1;  /* 月份从 1 开始 */

    /* 3. 计算日、时、分、秒 */
    ret.day  = timestamp / 86400 + 1;
    ret.hour = (timestamp % 86400) / 3600;
    ret.min  = (timestamp % 3600) / 60;
    ret.sec  = timestamp % 60;

    return ret;
}

/**
 * @brief  将日期值转换为时间值（秒）
 * @param[in] date  日期值
 * @return timeval 结构体（tv_msec 始终为 0）
 */
struct timeval hrtimer_date_to_time(struct dateval date)
{
    struct timeval result;
    int i = 0;

    result.tv_sec = 0;

    /* 累加所有过去年份的天数（考虑闰年） */
    for(i = 1970; i < date.year; i++) {
        result.tv_sec += (isleap(i) ? 366 : 365) * 86400;
    }

    /* 累加本年中的月份偏移 */
    result.tv_sec += (mon_yday[isleap(date.year)][date.month - 1] + date.day - 1) * 86400;
    result.tv_sec += date.hour * 3600 + date.min * 60 + date.sec;

    result.tv_msec = 0;

    return result;
}

#include "FreeRTOSConfig.h"

#if configGENERATE_RUN_TIME_STATS == 1

/** @brief CPU 使用率统计计数器 */
static unsigned long cpu_usage_counter;

/**
 * @brief  配置运行时统计定时器（TIM3）
 * @note   仅当 configGENERATE_RUN_TIME_STATS == 1 时编译
 */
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

/**
 * @brief  获取运行时计数器值
 * @return 当前计数（溢出次数 * 65530 + TIM3->CNT）
 */
unsigned long getRunTimeCounterValue(void)
{
    return cpu_usage_counter + TIM3->CNT;
}

/**
 * @brief  TIM3 更新中断处理函数
 */
void TIM3_IRQHandler(void)
{
	if(LL_TIM_IsActiveFlag_UPDATE(TIM3)){
        LL_TIM_ClearFlag_UPDATE(TIM3);
        cpu_usage_counter+=65530;
    }
}

#endif /* configGENERATE_RUN_TIME_STATS */
