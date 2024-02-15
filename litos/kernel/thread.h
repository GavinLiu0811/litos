#ifndef _LITOS_TASK_H_
#define _LITOS_TASK_H_

#include "litos_port.h"

#ifdef __cplusplus
extern "C" {
#endif

/***** thread *****/
tid_t lt_thread_create(thread_t thread_entry, const char * const name, const uint16_t stack_size, void * const parameters, int priority);
void lt_thread_delete(tid_t handle);
void lt_sleep(unsigned int sec);
void lt_msleep(unsigned int msec);
void lt_delay(unsigned int ticks);
unsigned int lt_thread_priority_get(tid_t handle);
void lt_thread_priority_set(tid_t handle,int prio);
void lt_thread_suspend(tid_t handle);
lt_status lt_thread_resume(tid_t handle);
tid_t lt_thread_self(void);
void lt_os_start(void);

#ifdef __cplusplus
}
#endif

#endif

