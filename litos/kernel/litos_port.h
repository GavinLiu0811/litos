#ifndef _LITOS_TYPE_H_
#define _LITOS_TYPE_H_

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "list.h"
#include "semphr.h"
#include "timers.h"

#define lt_enter_critical()       vPortEnterCritical()
#define lt_exit_critical()        vPortExitCritical()
#define lt_interrupt_disable()    portDISABLE_INTERRUPTS()
#define lt_interrupt_enable()     portENABLE_INTERRUPTS()

typedef enum{
	LT_OK = 0,
	LT_ERR = -100,
	LT_ERR_FULL = -101,
	LT_ERR_BUSY = -102,
	LT_ERR_EMPTY = -103,
    LT_ERR_TIMEOUT = -104,
}lt_status;

typedef enum{
	Q_POS_BACK      = queueSEND_TO_BACK,
	Q_POS_FRONT     = queueSEND_TO_FRONT,
	Q_POS_OVERWRITE = queueOVERWRITE,
}queue_position;


typedef TaskFunction_t          thread_t;
typedef TaskHandle_t            tid_t;
typedef QueueHandle_t           queue_t;
typedef QueueHandle_t           mutex_t;
typedef SemaphoreHandle_t       sem_t;
typedef TimerHandle_t           timer_t;
typedef TimerCallbackFunction_t timer_callback_t;


typedef unsigned int           size_t;

#define LT_WAIT_FOREVER        0xFFFFFFFF


#if   defined ( __CC_ARM )
  #include "cmsis_armcc.h"
#elif defined (__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050)
  #include "cmsis_armclang.h"
#elif defined ( __GNUC__ )
  #include "cmsis_gcc.h"
#endif

#endif
