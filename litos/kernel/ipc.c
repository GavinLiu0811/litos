#include "ipc.h"
#include "irq.h"

#ifdef __cplusplus
extern "C" {
#endif

/*   queue   */

queue_t lt_queue_create(const unsigned int queue_length, const unsigned int item_size)
{
	return xQueueGenericCreate( queue_length, item_size, queueQUEUE_TYPE_BASE );
}

lt_status lt_queue_send(queue_t que, const void * const buffer,unsigned int timeout,queue_position pos)
{
	lt_status ret;
	portBASE_TYPE task_woken = pdFALSE;
	if(lt_in_interrupt() != false){ 
		if(xQueueGenericSendFromISR( que, buffer, &task_woken, pos ) == pdTRUE){
			ret =  LT_OK;
		}else{
			ret =  LT_ERR_FULL;
		}
		portYIELD_FROM_ISR(task_woken);
	}else{
		if(xQueueGenericSend( que, buffer, timeout, pos ) == pdTRUE){
			ret =  LT_OK;
		}else{
			ret =  LT_ERR_FULL;
		}
	}
	return ret;
}

lt_status lt_queue_recv(queue_t que, void *  buffer,unsigned int timeout)
{
	lt_status ret;
	portBASE_TYPE task_woken = pdFALSE;
	if(lt_in_interrupt() != false){ 
		if(xQueueReceiveFromISR(que, buffer, &task_woken) == pdTRUE){
			ret =  LT_OK;
		}else{
			ret =  LT_ERR_EMPTY;
		}
		portYIELD_FROM_ISR(task_woken);
	}else{
		if(xQueueReceive(que, buffer, timeout) == pdTRUE){
			ret =  LT_OK;
		}else{
			ret =  LT_ERR;
		}
	}
	return ret;
}

lt_status lt_queue_delete (queue_t que)
{
  if(lt_in_interrupt() != false){ 
    return LT_ERR;
  }

  if (que == NULL) {
      return LT_ERR_EMPTY;
  }

  vQueueDelete(que);

  return LT_OK;
}



mutex_t lt_mutex_create(void)
{
#if ( configUSE_MUTEXES == 1)
	return xQueueCreateMutex(queueQUEUE_TYPE_MUTEX); 
#else
	return NULL;
#endif
}

lt_status lt_mutex_take(mutex_t lock, uint32_t millisec)
{
  TickType_t ticks;
  portBASE_TYPE taskWoken = pdFALSE;  
  
  
  if (lock == NULL) {
    return LT_ERR_EMPTY;
  }
  
  ticks = 0;
  if (millisec == LT_WAIT_FOREVER) {
    ticks = portMAX_DELAY;
  }else if (millisec != 0) {
    ticks = millisec / portTICK_PERIOD_MS;
    if (ticks == 0) {
      ticks = 1;
    }
  }
  
  if(lt_in_interrupt() != false){ 
    /* The mutex lock is not supported in ISR in FreeRTOS */
    return LT_ERR;
  }else if (xSemaphoreTake(lock, ticks) != pdTRUE) {
    return LT_ERR;
  }
  
  return LT_OK;
}

lt_status lt_mutex_release (mutex_t lock)
{
  lt_status result = LT_OK;
  portBASE_TYPE taskWoken = pdFALSE;
  
  if(lt_in_interrupt() != false){ 
    /* The mutex lock is not supported in ISR in FreeRTOS */
    return LT_ERR;
  }else if (xSemaphoreGive(lock) != pdTRUE) {
    result = LT_ERR;
  }
  return result;
}

lt_status lt_mutex_delete (mutex_t lock)
{
  if(lt_in_interrupt() > 0){ 
    return LT_ERR;
  }

  if (lock == NULL) {
    return LT_ERR_EMPTY;
  }

  /* FreeRTOS suggested to use vSemaphoreDelete */ 
  vSemaphoreDelete(lock); 

  return LT_OK;
}

sem_t lt_semaphore_create (int32_t count)
{ 
	sem_t sem;

#if (configUSE_COUNTING_SEMAPHORES == 1 )	
  // max count = count, initial count = 0
	sem = xSemaphoreCreateCounting(count, 0);
	return sem;
#else
	return NULL;
#endif
}

lt_status lt_semaphore_wait (sem_t sem, uint32_t timeout)
{
  TickType_t ticks;
  portBASE_TYPE taskWoken = pdFALSE;  
  
  
  if (sem == NULL) {
    return LT_ERR_EMPTY;
  }
  
  ticks = 0;
  if (timeout == LT_WAIT_FOREVER) {
    ticks = portMAX_DELAY;
  }
  else if (timeout != 0) {
    ticks = timeout / portTICK_PERIOD_MS;
    if (ticks == 0) {
      ticks = 1;
    }
  }
  
  if(lt_in_interrupt() != false){ 
    if (xSemaphoreTakeFromISR(sem, &taskWoken) != pdTRUE) {
      return LT_ERR;
    }
	  portYIELD_FROM_ISR(taskWoken);
  }else if (xSemaphoreTake(sem, ticks) != pdTRUE) {
    return LT_ERR;
  }
  
  return LT_OK;
}

lt_status lt_semaphore_release (sem_t sem)
{
  lt_status result = LT_OK;
  portBASE_TYPE taskWoken = pdFALSE;
    
  if(sem == NULL){
    return LT_ERR;
  }

  if(lt_in_interrupt() != false){ 
    if (xSemaphoreGiveFromISR(sem, &taskWoken) != pdTRUE) {
      return LT_ERR;
    }
    portYIELD_FROM_ISR(taskWoken);
  }
  else {
    if (xSemaphoreGive(sem) != pdTRUE) {
      result = LT_ERR;
    }
  }
  return result;
}

lt_status lt_semaphore_delete (sem_t sem)
{
  if(lt_in_interrupt() != false){ 
    return LT_ERR;
  }
  vSemaphoreDelete(sem);
  return LT_OK; 
}

#ifdef __cplusplus
}
#endif
