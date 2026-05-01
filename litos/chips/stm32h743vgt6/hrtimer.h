/**
 * @file    hrtimer.h
 * @brief   STM32H743VGT6 高精度定时器驱动头文件
 * @author  LitOS Team
 * @date    2024
 *
 * @details 提供基于 TIM2 的高精度时间基准，支持微秒级时间获取、
 *          绝对时间与日历时间转换、毫秒延时等功能。
 */

#ifndef __HR_TIMER_H_
#define __HR_TIMER_H_

#include <stdint.h>

/**
 * @brief 时间值结构体（秒 + 毫秒）
 */
struct timeval{
    unsigned int tv_sec;    /**< 秒 */
    unsigned int tv_msec;   /**< 毫秒 */
};

/**
 * @brief 日历日期/时间结构体
 */
struct dateval{
    unsigned int  year;   /**< 年 */
    unsigned char month;  /**< 月 (1~12) */
    unsigned char day;    /**< 日 (1~31) */
    unsigned char hour;   /**< 时 (0~23) */
    unsigned char min;    /**< 分 (0~59) */
    unsigned char sec;    /**< 秒 (0~59) */
};

/* 函数声明 */

/**
 * @brief 初始化高精度定时器
 *
 * 配置 TIM2 以 1 小时为周期产生中断，提供时间基准。
 */
void     hrtimer_init(void);

/**
 * @brief 毫秒级延时（忙等待）
 * @param ms 延时时长 (ms)
 */
void     mdelay(uint32_t ms);

/**
 * @brief 设置时间偏移量（用于校准 RTC）
 * @param sec 偏移秒数
 */
void     hrtimer_set_sec_offset(unsigned int sec);

/**
 * @brief 获取当前时间偏移量
 * @return 偏移秒数
 */
unsigned int hrtimer_get_sec_offset(void);

/**
 * @brief 获取当前时间值
 * @return 包含秒和毫秒的时间结构体
 */
struct timeval hrtimer_get_time(void);

/**
 * @brief 获取当前日历日期/时间
 * @return 包含年月日时分秒的日期结构体
 */
struct dateval hrtimer_get_date(void);

/**
 * @brief 将时间值转换为日历日期
 * @param tv 时间值（自 epoch 起的秒+毫秒）
 * @return 日历日期/时间结构体
 */
struct dateval hrtimer_time_to_date(struct timeval tv);

/**
 * @brief 将日历日期转换为时间值
 * @param dv 日历日期/时间结构体
 * @return 时间值（自 epoch 起的秒+毫秒）
 */
struct timeval hrtimer_date_to_time(struct dateval dv);

/**
 * @brief 获取当前微秒级时间戳
 * @return 自 epoch 起的微秒数
 */
unsigned long long  hrtimer_get_us(void);

#endif /* __HR_TIMER_H_ */
