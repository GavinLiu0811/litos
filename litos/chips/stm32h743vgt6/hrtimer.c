/**
 * @file    hrtimer.c
 * @brief   STM32H743VGT6 高精度定时器 (HR Timer) 驱动实现
 * @author  LitOS Team
 * @date    2024
 *
 * @details 基于 TIM2 提供高精度时间基准，支持：
 *          - 小时级时间累计（每小时产生一次中断）
 *          - 微秒级时间获取 (hrtimer_get_us)
 *          - 时间值与日历日期双向转换
 *          - 毫秒延时 (mdelay)
 *          - FreeRTOS 运行时统计 (configGENERATE_RUN_TIME_STATS)
 *
 *          TIM2 时钟源为 APB1 定时器时钟（240MHz），预分频 240 后得 1MHz
 *          （即 1μs/计数），自动重载值设为 3600000000（1 小时），
 *          每 1 小时产生一次中断更新 hrt_hours。
 *
 * ChangeLog:
 * - 2024: 初始版本
 */

#include "device.h"
#include "stm32h7xx_ll_tim.h"
#include "stm32h7xx_ll_bus.h"
#include "hrtimer.h"

/** @brief 小时计数器（在 TIM2 中断中递增） */
volatile unsigned int  hrt_hours;

/** @brief 时间偏移量（秒），用于校准 RTC */
volatile unsigned int  hrt_sec_offset = 0;

/**
 * @brief 初始化高精度定时器 (TIM2)
 *
 * @details 配置 TIM2：
 *          - 预分频 239（240MHz → 1MHz，即 1μs/计数）
 *          - 向上计数模式
 *          - 自动重载 3600000000（1 小时 = 60×60×1000000 μs）
 *          - 使能更新中断，优先级 6
 *          - 初始 hrt_hours = 0
 */
void hrtimer_init(void)
{	
  LL_TIM_InitTypeDef TIM_InitStruct = {0};
  LL_TIM_OC_InitTypeDef TIM_OC_InitStruct = {0};

  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM2);

  NVIC_SetPriority(TIM2_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(),6, 0));
  NVIC_EnableIRQ(TIM2_IRQn);

  TIM_InitStruct.Prescaler = 239;  // clock source of TIM2 is 240MHz(APB1 timer source)
  TIM_InitStruct.CounterMode = LL_TIM_COUNTERMODE_UP;
  TIM_InitStruct.Autoreload = (60*60*1000000);  // 1 interrupt per hour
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
 * @brief 设置时间偏移量
 * @param sec 偏移秒数（正数表示未来偏移）
 *
 * @details 用于将系统时间调整到实际时钟时间。
 *          获取时间时会在计算出的 epoch 秒数上叠加此偏移。
 */
void hrtimer_set_sec_offset(unsigned int sec)
{   
    hrt_sec_offset = sec;
}

/**
 * @brief 获取当前时间偏移量
 * @return 偏移秒数
 */
unsigned int hrtimer_get_sec_offset(void)
{   
    return hrt_sec_offset;
}

/**
 * @brief 获取当前时间值
 * @return 时间值结构体（秒 + 毫秒）
 *
 * @details 读取 TIM2 计数器（单位 μs）和 hrt_hours，
 *          计算自 epoch 起的秒和毫秒，并叠加 hrt_sec_offset。
 *
 * @note 非原子读取，若在中断附近调用可能需要二次确认。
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
 * @brief 获取当前微秒级时间戳
 * @return 自 epoch 起的微秒数 (unsigned long long)
 */
unsigned long long  hrtimer_get_us(void)
{
    unsigned long long ret;
    struct timeval now = hrtimer_get_time();

    ret = now.tv_sec * 1000000 + now.tv_msec;
    return ret;
}

/**
 * @brief 获取当前日历日期/时间
 * @return 日期结构体（年月日时分秒）
 */
struct dateval hrtimer_get_date(void)
{
    struct timeval time = hrtimer_get_time();
    return hrtimer_time_to_date(time);
}

/**
 * @brief 毫秒级延时（纯循环忙等待）
 * @param ms 延时时长 (ms)
 *
 * @note 循环计数值 4200 为经验值，具体时长依赖于 CPU 频率和编译器优化。
 */
void mdelay(uint32_t ms)
{
    volatile int i,j;
    for(i = 0;i < ms;i++){
        for(j = 0;j < 4200;j++);
    }
}

/**
 * @brief TIM2 更新中断服务函数
 *
 * @details 每小时触发一次，递增 hrt_hours 计数器。
 */
void TIM2_IRQHandler(void)
{
	if(LL_TIM_IsActiveFlag_UPDATE(TIM2)){
        LL_TIM_ClearFlag_UPDATE(TIM2); 
        hrt_hours++;
    } 
}

/**
 * @brief 每月累计天数表（非闰年/闰年）
 *
 * mon_yday[0] = 非闰年每月第 1 天在一年中的天数偏移
 * mon_yday[1] = 闰年每月第 1 天在一年中的天数偏移
 */
static unsigned int mon_yday[2][12] = {
    {0,31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334},
    {0,31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335},
};

/**
 * @brief 判断是否为闰年
 * @param year 公历年份
 * @return 闰年返回 1，否则返回 0
 */
static int isleap(int year)
{
    return (year) % 4 == 0 && ((year) % 100 != 0 || (year) % 400 == 0);
}

/**
 * @brief 将时间值（秒+毫秒）转换为日历日期
 * @param tv 时间值结构体
 * @return 日期结构体
 *
 * @details 将自 1970-01-01 00:00:00 UTC 起的秒数分解为
 *          年/月/日/时/分/秒。使用逐次递减法计算年份。
 */
struct dateval hrtimer_time_to_date(struct timeval tv)
{
    struct dateval ret;
    long timestamp = tv.tv_sec;

    // 1. 计算年份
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

    // 2. 计算月份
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
    ret.month += 1;  // 月份从1开始

    // 3. 计算日、时、分、秒
    ret.day  = timestamp / 86400 + 1;
    ret.hour = (timestamp % 86400) / 3600;
    ret.min  = (timestamp % 3600) / 60;
    ret.sec  = timestamp % 60;

    return ret;
}

/**
 * @brief 将日历日期转换为时间值（秒）
 * @param date 日期结构体
 * @return 时间值结构体
 *
 * @details 将指定日期转换为自 1970-01-01 00:00:00 UTC 起的秒数。
 *          考虑闰年因素，使用 mon_yday 表加速月份计算。
 */
struct timeval hrtimer_date_to_time(struct dateval date)
{
    struct timeval result;
    int i = 0;

    result.tv_sec = 0;

    // 累加所有过去年份的天数（考虑闰年）
    for(i = 1970; i < date.year; i++) {
        result.tv_sec += (isleap(i) ? 366 : 365) * 86400;
    }

    // 累加本年中的月份偏移
    result.tv_sec += (mon_yday[isleap(date.year)][date.month - 1] + date.day - 1) * 86400;
    result.tv_sec += date.hour * 3600 + date.min * 60 + date.sec;

    result.tv_msec = 0;

    return result;
}

/* FreeRTOS 运行时统计功能 */
#include "FreeRTOSConfig.h"
#if configGENERATE_RUN_TIME_STATS == 1

/** @brief FreeRTOS CPU 使用率统计计数器（记录 TIM3 溢出次数） */
static unsigned long cpu_usage_counter;

/**
 * @brief 配置 FreeRTOS 运行时统计定时器 (TIM3)
 *
 * @details 配置 TIM3 以约 10ms 周期产生更新中断。
 *          预分频 8399，自动重载 65530。
 *          使用 TIM3->CNT + cpu_usage_counter 组合提供高分辨率时间戳。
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
 * @brief 获取 FreeRTOS 运行时统计计数值
 * @return 当前计数值（包含 TIM3 计数器 + 溢出次数）
 */
unsigned long getRunTimeCounterValue(void)
{
    return cpu_usage_counter + TIM3->CNT;
}

/**
 * @brief TIM3 更新中断服务函数
 *
 * @details 在 TIM3 溢出时更新 cpu_usage_counter 计数器，
 *          与 TIM3->CNT 配合提供连续的高分辨率时间戳。
 */
void TIM3_IRQHandler(void)
{
	if(LL_TIM_IsActiveFlag_UPDATE(TIM3)){
        LL_TIM_ClearFlag_UPDATE(TIM3); 
        cpu_usage_counter+=65530;
    } 
}

#endif /* configGENERATE_RUN_TIME_STATS */
