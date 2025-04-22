#include "thread.h"
#include "irq.h"
#ifdef __cplusplus
extern "C" {
#endif

#include "thread.h"
#include "irq.h"      // for lt_in_isr()
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include "portmacro.h"

// Helper macro for milliseconds to ticks conversion
#ifndef pdMS_TO_TICKS
#define pdMS_TO_TICKS(x) ((TickType_t)(((x) + portTICK_PERIOD_MS - 1) / portTICK_PERIOD_MS))
#endif

// Create a new thread; stack_bytes is converted to words internally.
tid_t lt_thread_create(thread_t thread_entry,
                       const char * const name,
                       uint32_t stack_words,
                       void * const parameters,
                       UBaseType_t priority)
{
    TaskHandle_t thread_handle = NULL;
    // stop creating thread when in imterrupt
	if ( __get_IPSR() != 0U ) {
		return NULL;
	}

    if (xTaskCreate(thread_entry, name,
                    (uint16_t)stack_words,
                    parameters, priority,
                    &thread_handle) == pdPASS) {
        return (tid_t)thread_handle;
    }
    return NULL;
}

// Delete a thread
void lt_thread_delete(tid_t handle)
{
    if (lt_in_interrupt() || handle == NULL) {
        return;
    }
    vTaskDelete((TaskHandle_t)handle);
}

// Delay by seconds
void lt_sleep(uint32_t sec)
{
    if (lt_in_interrupt()) {
        return;
    }
    TickType_t ticks = pdMS_TO_TICKS(sec * 1000UL);
    vTaskDelay((ticks > 0) ? ticks : 1);
}

// Delay by milliseconds
void lt_msleep(uint32_t msec)
{
    if (lt_in_interrupt()) {
        return;
    }
    TickType_t ticks = pdMS_TO_TICKS(msec);
    vTaskDelay((ticks > 0) ? ticks : 1);
}

// Delay by Raw ticks
void lt_delay(TickType_t ticks)
{
    if (lt_in_interrupt()) {
        return;
    }
    vTaskDelay((ticks > 0) ? ticks : 1);
}

// Get current tick count
TickType_t lt_thread_get_tick(void)
{
    return xTaskGetTickCount();
}

// Get thread priority; safe in ISR
UBaseType_t lt_thread_priority_get(tid_t handle)
{
    if (handle == NULL) {
        return 0;
    }
    if (lt_in_interrupt()) {
        return uxTaskPriorityGetFromISR((TaskHandle_t)handle);
    }
    return uxTaskPriorityGet((TaskHandle_t)handle);
}

// Set thread priority; not supported in ISR
void lt_thread_priority_set(tid_t handle, UBaseType_t prio)
{
    if (lt_in_interrupt() || handle == NULL) {
        return;
    }
    vTaskPrioritySet((TaskHandle_t)handle, prio);
}

// Suspend thread; not supported in ISR
void lt_thread_suspend(tid_t handle)
{
    if (lt_in_interrupt() || handle == NULL) {
        return;
    }
    vTaskSuspend((TaskHandle_t)handle);
}

// Resume thread; safe in ISR
lt_status lt_thread_resume(tid_t handle)
{
    BaseType_t xYieldRequired = pdFALSE;
    if (handle == NULL) {
        return LT_ERR;
    }
    if (lt_in_interrupt()) {
        if (xTaskResumeFromISR((TaskHandle_t)handle) == pdPASS) {
            portYIELD_FROM_ISR(xYieldRequired);
            return LT_OK;
        }
        return LT_ERR;
    }
    vTaskResume((TaskHandle_t)handle);
    return LT_OK;
}

// Get current thread handle
tid_t lt_thread_self(void)
{
    return (tid_t)xTaskGetCurrentTaskHandle();
}

// Start the RTOS scheduler
void lt_os_start(void)
{
    vTaskStartScheduler();
    // Should never reach here
    for (;;);
}



