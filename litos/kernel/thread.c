/**
 * @file    thread.c
 * @brief   线程管理功能实现，封装 FreeRTOS 任务 API
 * @author  LITOS Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - 2025-01-01  initial version
 */
#include "thread.h"
#include "irq.h"
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include "portmacro.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 每秒对应的毫秒数 */
#define MSEC_PER_SEC  1000UL

/**
 * @brief  创建新线程
 * @param thread_entry  任务函数入口
 * @param name          任务名称
 * @param stack_words   栈大小（字为单位）
 * @param parameters    任务参数指针
 * @param priority      优先级
 * @retval 非NULL  线程句柄
 * @retval NULL    创建失败（中断上下文或无内存）
 */
tid_t lt_thread_create(thread_t thread_entry,
                       const char * const name,
                       uint32_t stack_words,
                       void * const parameters,
                       UBaseType_t priority)
{
    TaskHandle_t thread_handle = NULL;
    tid_t ret = NULL;

    /* 中断上下文中禁止创建任务 */
    if (__get_IPSR() != 0U) {
        ret = NULL;
    } else if (xTaskCreate(thread_entry, name,
                    (uint16_t)stack_words,
                    parameters, priority,
                    &thread_handle) == pdPASS) {
        ret = (tid_t)thread_handle;
    } else {
        ret = NULL;
    }
    return ret;
}

/**
 * @brief  删除指定线程
 * @param handle  待删除的线程句柄
 * @note   中断上下文中不做任何操作
 */
void lt_thread_delete(tid_t handle)
{
    if ((lt_in_interrupt() == false) && (handle != NULL)) {
        vTaskDelete((TaskHandle_t)handle);
    }
}

/**
 * @brief  当前线程休眠指定秒数
 * @param sec  休眠秒数
 * @note   中断上下文中不做任何操作
 */
void lt_sleep(uint32_t sec)
{
    if (lt_in_interrupt() == false) {
        TickType_t ticks = pdMS_TO_TICKS(sec * MSEC_PER_SEC);
        vTaskDelay((ticks > (TickType_t)0U) ? ticks : (TickType_t)1U);
    }
}

/**
 * @brief  当前线程休眠指定毫秒数
 * @param msec  休眠毫秒数
 * @note   中断上下文中不做任何操作
 */
void lt_msleep(uint32_t msec)
{
    if (lt_in_interrupt() == false) {
        TickType_t ticks = pdMS_TO_TICKS(msec);
        vTaskDelay((ticks > (TickType_t)0U) ? ticks : (TickType_t)1U);
    }
}

/**
 * @brief  当前线程休眠指定 tick 数
 * @param ticks  休眠 tick 数
 * @note   中断上下文中不做任何操作
 */
void lt_delay(TickType_t ticks)
{
    if (lt_in_interrupt() == false) {
        vTaskDelay((ticks > (TickType_t)0U) ? ticks : (TickType_t)1U);
    }
}

/**
 * @brief  获取系统滴答计数
 * @return 当前 tick 计数值
 */
TickType_t lt_thread_get_tick(void)
{
    return xTaskGetTickCount();
}

/**
 * @brief  获取指定线程优先级
 * @param handle  线程句柄
 * @return 线程优先级
 * @note   可在 ISR 中安全调用
 */
UBaseType_t lt_thread_priority_get(tid_t handle)
{
    UBaseType_t ret = (UBaseType_t)0U;

    if (handle != NULL) {
        if (lt_in_interrupt()) {
            ret = uxTaskPriorityGetFromISR((TaskHandle_t)handle);
        } else {
            ret = uxTaskPriorityGet((TaskHandle_t)handle);
        }
    }
    return ret;
}

/**
 * @brief  设置指定线程优先级
 * @param handle  线程句柄
 * @param prio    新优先级
 * @note   中断上下文中不做任何操作
 */
void lt_thread_priority_set(tid_t handle, UBaseType_t prio)
{
    if ((lt_in_interrupt() == false) && (handle != NULL)) {
        vTaskPrioritySet((TaskHandle_t)handle, prio);
    }
}

/**
 * @brief  挂起指定线程
 * @param handle  待挂起的线程句柄
 * @note   中断上下文中不做任何操作
 */
void lt_thread_suspend(tid_t handle)
{
    if ((lt_in_interrupt() == false) && (handle != NULL)) {
        vTaskSuspend((TaskHandle_t)handle);
    }
}

/**
 * @brief  恢复指定线程
 * @param handle  待恢复的线程句柄
 * @retval LT_OK  恢复成功
 * @retval LT_ERR 恢复失败（句柄无效或 ISR 恢复失败）
 * @note   支持在 ISR 中调用
 */
lt_status lt_thread_resume(tid_t handle)
{
    lt_status ret;
    BaseType_t xYieldRequired = pdFALSE;

    if (handle == NULL) {
        ret = LT_ERR;
    } else if (lt_in_interrupt()) {
        if (xTaskResumeFromISR((TaskHandle_t)handle) == pdPASS) {
            portYIELD_FROM_ISR(xYieldRequired);
            ret = LT_OK;
        } else {
            ret = LT_ERR;
        }
    } else {
        vTaskResume((TaskHandle_t)handle);
        ret = LT_OK;
    }
    return ret;
}

/**
 * @brief  获取当前正在执行的线程句柄
 * @return 当前线程句柄
 */
tid_t lt_thread_self(void)
{
    return (tid_t)xTaskGetCurrentTaskHandle();
}

/**
 * @brief  启动 RTOS 调度器
 * @note   调用后不返回；初始化时必须且只能调用一次
 */
void lt_os_start(void)
{
    vTaskStartScheduler();
    /* 正常情况下不应执行到这里 */
    for (;;) {
        /* 死循环，防止返回 */
    }
}

#ifdef __cplusplus
}
#endif
