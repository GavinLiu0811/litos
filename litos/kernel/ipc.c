/**
 * @file    ipc.c
 * @brief   进程间通信（IPC）功能实现，封装 FreeRTOS 队列/信号量/互斥量 API
 * @author  LITOS Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - 2025-01-01  initial version
 */
#include "ipc.h"
#include "irq.h"

#ifdef __cplusplus
extern "C" {
#endif

/*==================== 队列 Queue ====================*/

/**
 * @brief  创建消息队列
 * @param  queue_length  队列可容纳的消息个数
 * @param  item_size     每个消息的大小（字节）
 * @return 成功返回队列句柄，失败返回 NULL
 */
extern queue_t lt_queue_create(const unsigned int queue_length, const unsigned int item_size)
{
    return xQueueGenericCreate(queue_length, item_size, queueQUEUE_TYPE_BASE);
}

/**
 * @brief  发送消息到队列
 * @param  que      队列句柄
 * @param  buffer   消息数据缓冲区指针
 * @param  timeout  等待超时时间（tick）；LT_WAIT_FOREVER 表示无限等待
 * @param  pos      插入位置（Q_POS_BACK/Q_POS_FRONT/Q_POS_OVERWRITE）
 * @retval LT_OK        发送成功
 * @retval LT_ERR_FULL  队列已满
 * @note   支持在 ISR 中调用
 */
extern lt_status lt_queue_send(queue_t que, const void * const buffer, unsigned int timeout, queue_position pos)
{
    lt_status ret;
    BaseType_t task_woken = pdFALSE;

    if (lt_in_interrupt() != false) {
        if (xQueueGenericSendFromISR(que, buffer, &task_woken, pos) == pdTRUE) {
            ret = LT_OK;
        } else {
            ret = LT_ERR_FULL;
        }
        /* cppcheck-suppress misra-c2012-7.2 */
        portYIELD_FROM_ISR(task_woken);
    } else {
        if (xQueueGenericSend(que, buffer, timeout, pos) == pdTRUE) {
            ret = LT_OK;
        } else {
            ret = LT_ERR_FULL;
        }
    }
    return ret;
}

/**
 * @brief  从队列接收消息
 * @param  que      队列句柄
 * @param  buffer   消息数据接收缓冲区指针
 * @param  timeout  等待超时时间（tick）
 * @retval LT_OK         接收成功
 * @retval LT_ERR_EMPTY  队列为空
 * @retval LT_ERR        接收失败
 * @note   支持在 ISR 中调用
 */
extern lt_status lt_queue_recv(queue_t que, void *buffer, unsigned int timeout)
{
    lt_status ret;
    BaseType_t task_woken = pdFALSE;

    if (lt_in_interrupt() != false) {
        if (xQueueReceiveFromISR(que, buffer, &task_woken) == pdTRUE) {
            ret = LT_OK;
        } else {
            ret = LT_ERR_EMPTY;
        }
        /* cppcheck-suppress misra-c2012-7.2 */
        portYIELD_FROM_ISR(task_woken);
    } else {
        if (xQueueReceive(que, buffer, timeout) == pdTRUE) {
            ret = LT_OK;
        } else {
            ret = LT_ERR;
        }
    }
    return ret;
}

/**
 * @brief  删除消息队列
 * @param  que  队列句柄
 * @retval LT_OK        删除成功
 * @retval LT_ERR_EMPTY  队列句柄为空
 * @note   不能在 ISR 中调用
 */
extern lt_status lt_queue_delete(queue_t que)
{
    lt_status ret = LT_ERR;

    if (lt_in_interrupt() == false) {
        if (que != NULL) {
            vQueueDelete(que);
            ret = LT_OK;
        } else {
            ret = LT_ERR_EMPTY;
        }
    }
    return ret;
}

/*==================== 互斥量 Mutex ====================*/

/**
 * @brief  创建互斥量
 * @return 成功返回互斥量句柄；若 configUSE_MUTEXES 为 0 则返回 NULL
 */
mutex_t lt_mutex_create(void)
{
#if (configUSE_MUTEXES == 1)
    return xQueueCreateMutex(queueQUEUE_TYPE_MUTEX);
#else
    return NULL;
#endif
}

/**
 * @brief  获取（锁定）互斥量
 * @param  lock      互斥量句柄
 * @param  millisec  等待超时时间（毫秒）
 * @retval LT_OK        获取成功
 * @retval LT_ERR       获取失败（超时或在 ISR 中调用）
 * @retval LT_ERR_EMPTY 句柄为空
 * @note   不能在 ISR 中调用
 */
extern lt_status lt_mutex_take(mutex_t lock, uint32_t millisec)
{
    lt_status ret = LT_OK;
    TickType_t ticks;
    BaseType_t taskWoken = pdFALSE;

    if (lock == NULL) {
        ret = LT_ERR_EMPTY;
    } else {
        ticks = (TickType_t)0U;
        if (millisec == LT_WAIT_FOREVER) {
            ticks = portMAX_DELAY;
        } else if (millisec != 0U) {
            ticks = millisec / portTICK_PERIOD_MS;
            if (ticks == (TickType_t)0U) {
                ticks = (TickType_t)1U;
            }
        } else {
            /* timeout is 0, ticks stays 0 for no wait */
        }

        if (lt_in_interrupt() != false) {
            /* FreeRTOS 中互斥量不支持在 ISR 中使用 */
            ret = LT_ERR;
        } else if (xSemaphoreTake(lock, ticks) != pdTRUE) {
            ret = LT_ERR;
        } else {
            ret = LT_OK;
        }
    }
    return ret;
}

/**
 * @brief  释放（解锁）互斥量
 * @param  lock  互斥量句柄
 * @retval LT_OK  释放成功
 * @retval LT_ERR 释放失败（或在 ISR 中调用）
 * @note   不能在 ISR 中调用
 */
extern lt_status lt_mutex_release(mutex_t lock)
{
    lt_status result = LT_OK;
    BaseType_t taskWoken = pdFALSE;

    if (lt_in_interrupt() != false) {
        /* FreeRTOS 中互斥量不支持在 ISR 中使用 */
        result = LT_ERR;
    } else if (xSemaphoreGive(lock) != pdTRUE) {
        result = LT_ERR;
    } else {
        result = LT_OK;
    }
    return result;
}

/**
 * @brief  删除互斥量
 * @param  lock  互斥量句柄
 * @retval LT_OK        删除成功
 * @retval LT_ERR       在 ISR 中调用
 * @retval LT_ERR_EMPTY 句柄为空
 * @note   不能在 ISR 中调用
 */
extern lt_status lt_mutex_delete(mutex_t lock)
{
    lt_status ret = LT_OK;

    if (lt_in_interrupt() != false) {
        ret = LT_ERR;
    } else if (lock == NULL) {
        ret = LT_ERR_EMPTY;
    } else {
        /* FreeRTOS 建议使用 vSemaphoreDelete 删除 */
        vSemaphoreDelete(lock);
        ret = LT_OK;
    }
    return ret;
}

/*==================== 信号量 Semaphore ====================*/

/**
 * @brief  创建计数信号量
 * @param  count  信号量的最大计数值
 * @return 成功返回信号量句柄；若 configUSE_COUNTING_SEMAPHORES 为 0 则返回 NULL
 */
sem_t lt_semaphore_create(int32_t count)
{
    sem_t sem;

#if (configUSE_COUNTING_SEMAPHORES == 1)
    /* 最大计数值 = count，初始计数值 = 0 */
    sem = xSemaphoreCreateCounting(count, (BaseType_t)0);
    return sem;
#else
    return NULL;
#endif
}

/**
 * @brief  等待（获取）信号量
 * @param  sem      信号量句柄
 * @param  timeout  等待超时时间（毫秒）
 * @retval LT_OK        获取成功
 * @retval LT_ERR       获取失败（超时）
 * @retval LT_ERR_EMPTY 句柄为空
 * @note   可在 ISR 中调用，ISR 中不支持超时等待
 */
extern lt_status lt_semaphore_wait(sem_t sem, uint32_t timeout)
{
    lt_status ret = LT_OK;
    TickType_t ticks;
    BaseType_t taskWoken = pdFALSE;

    if (sem == NULL) {
        ret = LT_ERR_EMPTY;
    } else {
        ticks = (TickType_t)0U;
        if (timeout == LT_WAIT_FOREVER) {
            ticks = portMAX_DELAY;
        } else if (timeout != 0U) {
            ticks = timeout / portTICK_PERIOD_MS;
            if (ticks == (TickType_t)0U) {
                ticks = (TickType_t)1U;
            }
        } else {
            /* timeout is 0, ticks stays 0 for no wait */
        }

        if (lt_in_interrupt() != false) {
            if (xSemaphoreTakeFromISR(sem, &taskWoken) != pdTRUE) {
                ret = LT_ERR;
            } else {
                /* cppcheck-suppress misra-c2012-7.2 */
                portYIELD_FROM_ISR(taskWoken);
            }
        } else if (xSemaphoreTake(sem, ticks) != pdTRUE) {
            ret = LT_ERR;
        } else {
            ret = LT_OK;
        }
    }
    return ret;
}

/**
 * @brief  释放（给予）信号量
 * @param  sem  信号量句柄
 * @retval LT_OK  释放成功
 * @retval LT_ERR 释放失败（句柄无效）
 * @note   可在 ISR 中调用
 */
extern lt_status lt_semaphore_release(sem_t sem)
{
    lt_status ret = LT_OK;
    BaseType_t taskWoken = pdFALSE;

    if (sem == NULL) {
        ret = LT_ERR;
    } else if (lt_in_interrupt() != false) {
        if (xSemaphoreGiveFromISR(sem, &taskWoken) != pdTRUE) {
            ret = LT_ERR;
        } else {
            /* cppcheck-suppress misra-c2012-7.2 */
            portYIELD_FROM_ISR(taskWoken);
        }
    } else {
        if (xSemaphoreGive(sem) != pdTRUE) {
            ret = LT_ERR;
        } else {
            ret = LT_OK;
        }
    }
    return ret;
}

/**
 * @brief  删除信号量
 * @param  sem  信号量句柄
 * @retval LT_OK  删除成功
 * @retval LT_ERR 在 ISR 中调用
 * @note   不能在 ISR 中调用
 */
extern lt_status lt_semaphore_delete(sem_t sem)
{
    lt_status ret = LT_OK;

    if (lt_in_interrupt() != false) {
        ret = LT_ERR;
    } else {
        vSemaphoreDelete(sem);
        ret = LT_OK;
    }
    return ret;
}

#ifdef __cplusplus
}
#endif
