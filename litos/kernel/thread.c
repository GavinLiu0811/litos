#include "thread.h"
#include "irq.h"
#ifdef __cplusplus
extern "C" {
#endif


/*  thread  */
tid_t lt_thread_create(thread_t thread_entry, const char * const name, const uint16_t stack_size, void * const parameters, int priority)
{
	TaskHandle_t thread_handle;
	if( xTaskCreate( ( thread_entry ), ( name ), ( stack_size ), ( parameters ), ( priority ), ( &thread_handle )) == pdPASS){
		return (tid_t)thread_handle;
	}else{
		return NULL;
	}
}

void lt_thread_delete(tid_t handle)
{
	vTaskDelete(handle);
}

void lt_sleep(unsigned int sec)
{
	vTaskDelay(sec * LT_TICK_RATE_HZ);
}

void lt_msleep(unsigned int msec)
{
	TickType_t ticks = msec * LT_TICK_RATE_HZ / 1000;
	vTaskDelay(ticks > 0 ? ticks : 1);
}

void lt_delay(unsigned int ticks)
{
	vTaskDelay(ticks);
}

unsigned int lt_thread_priority_get(tid_t handle)
{
	if(lt_get_interrupt_nest() > 0){
		return uxTaskPriorityGetFromISR(handle);
	}else{
		return uxTaskPriorityGet(handle);
	}
	
}

tid_t lt_thread_self(void)
{
    return (tid_t)xTaskGetCurrentTaskHandle();
}

void lt_thread_priority_set(tid_t handle,int prio)
{
	vTaskPrioritySet(handle,prio);
}

void lt_thread_suspend(tid_t handle)
{
	vTaskSuspend(handle);
}

lt_status lt_thread_resume(tid_t handle)
{
	if(lt_get_interrupt_nest() > 0){
		if(xTaskResumeFromISR(handle) == pdTRUE){
			portYIELD_FROM_ISR(pdTRUE);
		}
	}else{
		vTaskResume(handle);
	}
	return LT_OK;
}

void lt_os_start(void)
{
	vTaskStartScheduler();
}

#ifdef __cplusplus
}
#endif
