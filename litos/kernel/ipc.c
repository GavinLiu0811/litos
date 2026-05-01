#include "ipc.h"
#include "irq.h"

#ifdef __cplusplus
extern "C" {
#endif

/*   queue   */

extern queue_t lt_queue_create(const unsigned int queue_length, const unsigned int item_size)
{
    return xQueueGenericCreate(queue_length, item_size, queueQUEUE_TYPE_BASE);
}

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

mutex_t lt_mutex_create(void)
{
#if (configUSE_MUTEXES == 1)
    return xQueueCreateMutex(queueQUEUE_TYPE_MUTEX);
#else
    return NULL;
#endif
}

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
            /* The mutex lock is not supported in ISR in FreeRTOS */
            ret = LT_ERR;
        } else if (xSemaphoreTake(lock, ticks) != pdTRUE) {
            ret = LT_ERR;
        } else {
            ret = LT_OK;
        }
    }
    return ret;
}

extern lt_status lt_mutex_release(mutex_t lock)
{
    lt_status result = LT_OK;
    BaseType_t taskWoken = pdFALSE;

    if (lt_in_interrupt() != false) {
        /* The mutex lock is not supported in ISR in FreeRTOS */
        result = LT_ERR;
    } else if (xSemaphoreGive(lock) != pdTRUE) {
        result = LT_ERR;
    } else {
        result = LT_OK;
    }
    return result;
}

extern lt_status lt_mutex_delete(mutex_t lock)
{
    lt_status ret = LT_OK;

    if (lt_in_interrupt() != false) {
        ret = LT_ERR;
    } else if (lock == NULL) {
        ret = LT_ERR_EMPTY;
    } else {
        /* FreeRTOS suggested to use vSemaphoreDelete */
        vSemaphoreDelete(lock);
        ret = LT_OK;
    }
    return ret;
}

sem_t lt_semaphore_create(int32_t count)
{
    sem_t sem;

#if (configUSE_COUNTING_SEMAPHORES == 1)
    /* max count = count, initial count = 0 */
    sem = xSemaphoreCreateCounting(count, (BaseType_t)0);
    return sem;
#else
    return NULL;
#endif
}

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
