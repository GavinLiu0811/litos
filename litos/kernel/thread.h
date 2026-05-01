/**
 * @file    thread.h
 * @brief   LITOS RTOS 线程管理接口定义
 * @author  LITOS Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - 2025-01-01  initial version
 */
#ifndef _LITOS_TASK_H_
#define _LITOS_TASK_H_

#include "litos_port.h"
#include "irq.h"          /* for lt_in_isr() */
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  创建新线程（任务）
 * @param thread_entry  任务函数入口点
 * @param name          任务名称（以 null 结尾的字符串）
 * @param stack_words   栈大小（以字为单位）
 * @param parameters    传递给任务的参数指针
 * @param priority      任务优先级（0 ~ configMAX_PRIORITIES-1）
 * @retval 非 NULL      成功，返回线程句柄
 * @retval NULL         创建失败（如在 ISR 中调用或内存不足）
 */
tid_t lt_thread_create(thread_t thread_entry,
                       const char * const name,
                       uint32_t stack_words,
                       void * const parameters,
                       UBaseType_t priority);

/**
 * @brief  删除指定线程
 * @param handle  待删除的线程句柄
 * @note   不能在 ISR 中调用
 */
void lt_thread_delete(tid_t handle);

/**
 * @brief  让当前线程休眠指定秒数
 * @param sec  休眠秒数
 * @note   不能在 ISR 中调用
 */
void lt_sleep(uint32_t sec);

/**
 * @brief  让当前线程休眠指定毫秒数
 * @param msec  休眠毫秒数
 * @note   不能在 ISR 中调用
 */
void lt_msleep(uint32_t msec);

/**
 * @brief  让当前线程休眠指定 tick 数
 * @param ticks  休眠的 tick 数
 * @note   不能在 ISR 中调用
 */
void lt_delay(TickType_t ticks);

/**
 * @brief  获取指定线程的优先级
 * @param handle  线程句柄
 * @return 线程优先级
 * @note   可在 ISR 中调用
 */
UBaseType_t lt_thread_priority_get(tid_t handle);

/**
 * @brief  设置指定线程的优先级
 * @param handle  线程句柄
 * @param prio    新优先级
 * @note   不能在 ISR 中调用
 */
void lt_thread_priority_set(tid_t handle, UBaseType_t prio);

/**
 * @brief  挂起指定线程
 * @param handle  待挂起的线程句柄
 * @note   不能在 ISR 中调用
 */
void lt_thread_suspend(tid_t handle);

/**
 * @brief  恢复指定线程
 * @param handle  待恢复的线程句柄
 * @retval LT_OK   恢复成功
 * @retval LT_ERR  恢复失败（如句柄无效或从 ISR 中恢复失败）
 * @note   可在 ISR 中调用
 */
lt_status lt_thread_resume(tid_t handle);

/**
 * @brief  获取当前正在执行的线程句柄
 * @return 当前线程句柄
 */
tid_t lt_thread_self(void);

/**
 * @brief  启动 RTOS 调度器
 * @note   系统初始化时必须且只能调用一次；调用后不返回
 */
void lt_os_start(void);

/**
 * @brief  获取当前系统滴答计数
 * @return 当前 tick 计数值
 */
TickType_t lt_thread_get_tick(void);

#ifdef __cplusplus
}
#endif

#endif /* _LITOS_TASK_H_ */
