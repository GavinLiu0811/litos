#include "thread.h"
#include "irq.h"
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include "portmacro.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Constants for tick conversion */
#define MSEC_PER_SEC  1000UL

/* Create a new thread; stack_bytes is converted to words internally. */
tid_t lt_thread_create(thread_t thread_entry,
                       const char * const name,
                       uint32_t stack_words,
                       void * const parameters,
                       UBaseType_t priority)
{
    TaskHandle_t thread_handle = NULL;
    tid_t ret = NULL;

    /* stop creating thread when in interrupt */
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

/* Delete a thread */
void lt_thread_delete(tid_t handle)
{
    if ((lt_in_interrupt() == false) && (handle != NULL)) {
        vTaskDelete((TaskHandle_t)handle);
    }
}

/* Delay by seconds */
void lt_sleep(uint32_t sec)
{
    if (lt_in_interrupt() == false) {
        TickType_t ticks = pdMS_TO_TICKS(sec * MSEC_PER_SEC);
        vTaskDelay((ticks > (TickType_t)0U) ? ticks : (TickType_t)1U);
    }
}

/* Delay by milliseconds */
void lt_msleep(uint32_t msec)
{
    if (lt_in_interrupt() == false) {
        TickType_t ticks = pdMS_TO_TICKS(msec);
        vTaskDelay((ticks > (TickType_t)0U) ? ticks : (TickType_t)1U);
    }
}

/* Delay by Raw ticks */
void lt_delay(TickType_t ticks)
{
    if (lt_in_interrupt() == false) {
        vTaskDelay((ticks > (TickType_t)0U) ? ticks : (TickType_t)1U);
    }
}

/* Get current tick count */
TickType_t lt_thread_get_tick(void)
{
    return xTaskGetTickCount();
}

/* Get thread priority; safe in ISR */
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

/* Set thread priority; not supported in ISR */
void lt_thread_priority_set(tid_t handle, UBaseType_t prio)
{
    if ((lt_in_interrupt() == false) && (handle != NULL)) {
        vTaskPrioritySet((TaskHandle_t)handle, prio);
    }
}

/* Suspend thread; not supported in ISR */
void lt_thread_suspend(tid_t handle)
{
    if ((lt_in_interrupt() == false) && (handle != NULL)) {
        vTaskSuspend((TaskHandle_t)handle);
    }
}

/* Resume thread; safe in ISR */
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

/* Get current thread handle */
tid_t lt_thread_self(void)
{
    return (tid_t)xTaskGetCurrentTaskHandle();
}

/* Start the RTOS scheduler */
void lt_os_start(void)
{
    vTaskStartScheduler();
    /* Should never reach here */
    for (;;) {
        /* loop forever */
    }
}

#ifdef __cplusplus
}
#endif
