#ifndef _LITOS_TASK_H_
#define _LITOS_TASK_H_

#include "litos_port.h"
#include "irq.h"          // for lt_in_isr()
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Create a new thread (task).
 * @param thread_entry  Task function entry point.
 * @param name          Task name (null-terminated string).
 * @param stack_bytes   Stack size in bytes.
 * @param parameters    Pointer passed as parameter to the task.
 * @param priority      Task priority (0 to configMAX_PRIORITIES-1).
 * @return Handle to the created thread, or NULL on failure.
 */
tid_t lt_thread_create(thread_t thread_entry,
                       const char * const name,
                       uint32_t stack_words,
                       void * const parameters,
                       UBaseType_t priority);

/**
 * Delete a thread.
 * @param handle  Thread handle to delete.
 */
void lt_thread_delete(tid_t handle);

/**
 * Delay the calling thread for a number of seconds.
 * Not safe in ISR (no effect if called from ISR).
 */
void lt_sleep(uint32_t sec);

/**
 * Delay the calling thread for a number of milliseconds.
 * Not safe in ISR (no effect if called from ISR).
 */
void lt_msleep(uint32_t msec);

/**
 * Delay the calling thread for a number of ticks.
 * Not safe in ISR (no effect if called from ISR).
 */
void lt_delay(TickType_t ticks);

/**
 * Get current thread priority.
 * Can be called from ISR.
 */
UBaseType_t lt_thread_priority_get(tid_t handle);

/**
 * Set thread priority.
 * Not safe in ISR (no effect if called from ISR).
 */
void lt_thread_priority_set(tid_t handle, UBaseType_t prio);

/**
 * Suspend a thread.
 * Not safe in ISR (no effect if called from ISR).
 */
void lt_thread_suspend(tid_t handle);

/**
 * Resume a thread.
 * Can be called from ISR.
 * @return LT_OK on success, LT_ERR on failure.
 */
lt_status lt_thread_resume(tid_t handle);

/**
 * Get handle of the currently executing thread.
 */
tid_t lt_thread_self(void);

/**
 * Start the RTOS scheduler. Must be called once at system init.
 */
void lt_os_start(void);

/**
 * Get the current tick count.
 */
TickType_t lt_thread_get_tick(void);

#ifdef __cplusplus
}
#endif

#endif // _LITOS_TASK_H_
