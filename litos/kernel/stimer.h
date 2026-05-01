/**
 * @file    stimer.h
 * @brief   软件定时器管理器接口定义
 * @author  LITOS Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - 2025-01-01  initial version
 *
 * @details 提供基于系统 tick 的软件定时器管理功能，
 *          支持定时器的创建、删除、启停及周期调整。
 *          可配置为单次触发或自动重载模式。
 */
#ifndef _LITOS_STIMER_H_
#define _LITOS_STIMER_H_

#include "litos_port.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 最大软件定时器数量 */
#define SOFT_TIMER_NUM_MAX  32

struct soft_timer_s;

/** @brief 软件定时器回调函数类型 */
typedef void (*stimer_callback_t)(int param);

/**
 * @brief 软件定时器结构体
 */
struct soft_timer_s{
    int  param;                            /**< 回调参数                      */
    unsigned int exec_time;                /**< 定时器触发执行的绝对时间       */
    unsigned int period;                   /**< 定时器周期（tick 数）         */
    char name[LT_MAX_OBJ_NAME_LEN];        /**< 定时器名称                    */
    bool auto_reload;                      /**< 是否自动重载（周期模式）      */
    bool enable;                           /**< 定时器是否使能                */
    stimer_callback_t callback;            /**< 回调函数指针                  */
};

/**
 * @brief 软件定时器管理器结构体
 */
struct soft_timer_manager_s{
    mutex_t lock;                                          /**< 互斥锁，保护定时器列表的并发访问 */
    struct soft_timer_s timer_list[SOFT_TIMER_NUM_MAX];    /**< 定时器数组                       */
    unsigned int timer;                                    /**< 当前系统 tick 计数值            */
};

/**
 * @brief  初始化软件定时器管理器
 * @param  man  定时器管理器指针
 */
void soft_timer_manager_init(struct soft_timer_manager_s *man);

/**
 * @brief  添加一个软件定时器
 * @param  man         定时器管理器指针
 * @param  name        定时器名称
 * @param  period      定时器周期（tick 数）
 * @param  auto_reload 是否自动重载
 * @param  cb          回调函数指针
 * @param  param       回调参数
 * @retval >=0         成功，返回定时器 ID
 * @retval -1          管理器指针为 NULL
 * @retval -2          定时器列表已满
 * @retval -6          互斥量获取失败
 */
int soft_timer_manager_add_timer(struct soft_timer_manager_s *man, char *name, unsigned int period, bool auto_reload, stimer_callback_t cb, int param);

/**
 * @brief  删除指定软件定时器
 * @param  man      定时器管理器指针
 * @param  timer_id 定时器 ID
 * @retval 0        删除成功
 * @retval -1       管理器指针为 NULL
 * @retval -2       timer_id 无效
 */
int soft_timer_manager_delete_timer(struct soft_timer_manager_s *man, int timer_id);

/**
 * @brief  启动指定定时器
 * @param  man      定时器管理器指针
 * @param  timer_id 定时器 ID
 * @param  delay    启动延迟（tick 数）
 * @retval 0        启动成功
 * @retval -1       管理器指针为 NULL
 * @retval -2       timer_id 无效
 * @retval -3       回调函数为 NULL
 * @retval -4       周期为 0
 */
int soft_timer_manager_start_timer(struct soft_timer_manager_s *man, int timer_id, int delay);

/**
 * @brief  停止指定定时器
 * @param  man      定时器管理器指针
 * @param  timer_id 定时器 ID
 * @retval 0        停止成功
 * @retval -1       管理器指针为 NULL
 * @retval -2       timer_id 无效
 */
int soft_timer_manager_stop_timer(struct soft_timer_manager_s *man, int timer_id);

/**
 * @brief  设置指定定时器的周期
 * @param  man      定时器管理器指针
 * @param  timer_id 定时器 ID
 * @param  period   新周期值（tick 数）
 * @retval 0        设置成功
 * @retval -1       管理器指针为 NULL
 * @retval -2       timer_id 无效
 */
int soft_timer_manager_set_period(struct soft_timer_manager_s *man, int timer_id, unsigned period);

/**
 * @brief  设置指定定时器的回调参数
 * @param  man      定时器管理器指针
 * @param  timer_id 定时器 ID
 * @param  param    新参数值
 * @retval 0        设置成功
 * @retval -1       管理器指针为 NULL
 * @retval -2       timer_id 无效
 */
int soft_timer_manager_set_param(struct soft_timer_manager_s *man, int timer_id, int param);

/**
 * @brief  运行软件定时器管理器（每个 tick 调用一次）
 * @param  man   定时器管理器指针
 * @param  time  当前系统 tick 值
 * @return 0
 */
int soft_timer_manager_run(struct soft_timer_manager_s *man, unsigned int time);


#ifdef __cplusplus
}
#endif

#endif
