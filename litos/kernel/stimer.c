/**
 * @file    stimer.c
 * @brief   软件定时器管理器实现
 * @author  LITOS Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - 2025-01-01  initial version
 *
 * @details 实现软件定时器的创建、删除、启停、周期调整及运行逻辑。
 *          使用互斥量保护定时器列表的并发访问。
 */
#include "stimer.h"
#include "litos.h"
#include <string.h>

/**
 * @brief  初始化软件定时器管理器
 * @param  man  定时器管理器指针
 * @note   初始化定时器名称为空，创建内部互斥锁，清零当前 tick
 */
void soft_timer_manager_init(struct soft_timer_manager_s *man)
{
    int i;
    for (i = 0; i < LT_MAX_OBJ_NAME_LEN; i = i + 1) {
        man->timer_list[i].name[0] = (char)0;
    }

    man->lock = lt_mutex_create();

    man->timer = 0U;
}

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
 * @note   添加时定时器默认处于禁用状态，需调用 start_timer 激活
 */
int soft_timer_manager_add_timer(struct soft_timer_manager_s *man, char *name, unsigned int period, bool auto_reload, stimer_callback_t cb, int param)
{
    struct soft_timer_s *new_timer = NULL;
    int timer_id = -6;
    int i;
    unsigned int period_local = period;

    if (man != NULL) {
        if (period_local < 1U) {
            period_local = 0U;
        }

        if (lt_mutex_take(man->lock, 10000U) == LT_OK) {
            for (i = 0; i < LT_MAX_OBJ_NAME_LEN; i = i + 1) {
                if (man->timer_list[i].name[0] == (char)0) {
                    new_timer = &(man->timer_list[i]);
                    timer_id = i;
                    break;
                }
            }

            if (new_timer == NULL) {
                timer_id = -2;
            } else {
                (void)strcpy(new_timer->name, name);

                new_timer->period = period_local;
                new_timer->callback = cb;
                new_timer->auto_reload = auto_reload;
                new_timer->enable = false;
                new_timer->param = param;
            }

            (void)lt_mutex_release(man->lock);
        }
    } else {
        timer_id = -1;
    }
    return timer_id;
}

/**
 * @brief  删除指定软件定时器
 * @param  man      定时器管理器指针
 * @param  timer_id 定时器 ID
 * @retval 0        删除成功
 * @retval -1       管理器指针为 NULL
 * @retval -2       timer_id 无效
 * @note   通过将定时器名称首字符置 0 来标记该槽位为空闲
 */
int soft_timer_manager_delete_timer(struct soft_timer_manager_s *man, int timer_id)
{
    int ret = -1;

    if (man == NULL) {
        ret = -1;
    } else if ((timer_id < 0) || (timer_id >= SOFT_TIMER_NUM_MAX)) {
        ret = -2;
    } else {
        if (lt_mutex_take(man->lock, 10000U) == LT_OK) {
            man->timer_list[timer_id].name[0] = (char)0;
            (void)lt_mutex_release(man->lock);
        }
        ret = 0;
    }
    return ret;
}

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
 * @note   启动后定时器的首次执行时间为：当前 tick + period + delay
 */
int soft_timer_manager_start_timer(struct soft_timer_manager_s *man, int timer_id, int delay)
{
    int ret = 0;

    if (man == NULL) {
        ret = -1;
    } else if ((timer_id < 0) || (timer_id >= SOFT_TIMER_NUM_MAX)) {
        ret = -2;
    } else if (man->timer_list[timer_id].callback == NULL) {
        ret = -3;
    } else if (man->timer_list[timer_id].period == 0U) {
        ret = -4;
    } else {
        man->timer_list[timer_id].exec_time = (man->timer_list[timer_id].period + man->timer + (unsigned int)delay);
        man->timer_list[timer_id].enable = true;
        ret = 0;
    }
    return ret;
}

/**
 * @brief  停止指定定时器
 * @param  man      定时器管理器指针
 * @param  timer_id 定时器 ID
 * @retval 0        停止成功
 * @retval -1       管理器指针为 NULL
 * @retval -2       timer_id 无效
 */
int soft_timer_manager_stop_timer(struct soft_timer_manager_s *man, int timer_id)
{
    int ret = 0;

    if (man == NULL) {
        ret = -1;
    } else if ((timer_id < 0) || (timer_id >= SOFT_TIMER_NUM_MAX)) {
        ret = -2;
    } else {
        man->timer_list[timer_id].enable = false;
        ret = 0;
    }
    return ret;
}

/**
 * @brief  设置指定定时器的周期
 * @param  man      定时器管理器指针
 * @param  timer_id 定时器 ID
 * @param  period   新周期值（tick 数）
 * @retval 0        设置成功
 * @retval -1       管理器指针为 NULL
 * @retval -2       timer_id 无效
 */
int soft_timer_manager_set_period(struct soft_timer_manager_s *man, int timer_id, unsigned int period)
{
    int ret = 0;

    if (man == NULL) {
        ret = -1;
    } else if ((timer_id < 0) || (timer_id >= SOFT_TIMER_NUM_MAX)) {
        ret = -2;
    } else {
        man->timer_list[timer_id].period = period;
        ret = 0;
    }
    return ret;
}

/**
 * @brief  运行软件定时器管理器（每个 tick 调用一次）
 * @param  man   定时器管理器指针
 * @param  time  当前系统 tick 值
 * @return 0
 * @note   遍历所有使能的定时器，检查是否到达执行时间。
 *         - 到达执行时间的定时器触发回调。
 *         - 自动重载模式：重新计算下一次执行时间。
 *         - 单次模式：执行完毕后禁用定时器。
 */
int soft_timer_manager_run(struct soft_timer_manager_s *man, unsigned int time)
{
    struct soft_timer_s *timer;
    int i;

    man->timer = time;

    for (i = 0; i < SOFT_TIMER_NUM_MAX; i = i + 1) {
        timer = &(man->timer_list[i]);

        if (timer->enable == true) {
            if (timer->exec_time <= man->timer) {
                if (timer->callback != NULL) {
                    timer->callback(timer->param);
                }

                if (timer->auto_reload == true) {
                    timer->exec_time = man->timer + timer->period;
                } else {
                    timer->enable = false;
                }
            }
        }
    }
    return 0;
}
