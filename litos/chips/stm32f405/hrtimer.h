/**
 * @file    hrtimer.h
 * @brief   高精度定时器驱动头文件，提供时间获取和日期转换功能
 * @author  Auto-generated
 * @date    2025-05-01
 *
 * ChangeLog:
 * - 初始版本
 */

#ifndef __HR_TIMER_H_
#define __HR_TIMER_H_

#include <stdint.h>

/**
 * @brief 时间值结构体（时分秒+毫秒）
 */
struct timeval{
    unsigned int tv_sec;   /**< 秒数（自 epoch 偏移） */
    unsigned int tv_msec;  /**< 毫秒数 */
};

/**
 * @brief 日期值结构体
 */
struct dateval{
    unsigned int  year;    /**< 年份（如 2025） */
    unsigned char month;   /**< 月份（1~12） */
    unsigned char day;     /**< 日（1~31） */
    unsigned char hour;    /**< 时（0~23） */
    unsigned char min;     /**< 分（0~59） */
    unsigned char sec;     /**< 秒（0~59） */
};

/**
 * @brief  初始化高精度定时器（TIM2，1秒/10000 分辨率）
 */
void     hrtimer_init(void);

/**
 * @brief  毫秒级忙等待延时
 * @param[in] ms  延时毫秒数
 */
void     mdelay(uint32_t ms);

/**
 * @brief  设置时间偏移量（秒）
 * @param[in] sec  要设置的偏移秒数
 */
void     hrtimer_set_sec_offset(unsigned int sec);

/**
 * @brief  获取当前时间偏移量（秒）
 * @return 偏移秒数
 */
unsigned int hrtimer_get_sec_offset(void);

/**
 * @brief  获取当前时间
 * @return timeval 结构体（秒+毫秒）
 */
struct timeval hrtimer_get_time(void);

/**
 * @brief  获取当前日期时间
 * @return dateval 结构体
 */
struct dateval hrtimer_get_date(void);

/**
 * @brief  将时间值转为日期值
 * @param[in] tv  时间值
 * @return dateval 结构体
 */
struct dateval hrtimer_time_to_date(struct timeval tv);

/**
 * @brief  将日期值转为时间值
 * @param[in] dv  日期值
 * @return timeval 结构体
 */
struct timeval hrtimer_date_to_time(struct dateval dv);

/**
 * @brief  获取当前微秒时间戳
 * @return 微秒级时间戳
 */
unsigned long long  hrtimer_get_us(void);

#endif /* __HR_TIMER_H_ */
