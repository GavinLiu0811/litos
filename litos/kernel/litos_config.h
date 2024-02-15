#ifndef _LITOS_CONFIG_H_
#define _LITOS_CONFIG_H_

#include <stdint.h>
#include <stdbool.h>

extern uint32_t SystemCoreClock;


/*********kernel**********/
#define LT_USE_PREEMPTION				1
#define LT_USE_IDLE_HOOK				0
#define LT_USE_TICK_HOOK				0
#define LT_CPU_CLOCK_HZ					( SystemCoreClock )
#define LT_TICK_RATE_HZ					( 1000 )
#define LT_MAX_PRIORITIES				( 32 )
#define LT_MINIMAL_STACK_SIZE			( 512 )
#define LT_TOTAL_HEAP_SIZE				( 80 * 1024 )
#define LT_MAX_OBJ_NAME_LEN				( 20 )
#define LT_USE_TRACE_FACILITY			1
#define LT_USE_16_BIT_TICKS				0
#define LT_IDLE_SHOULD_YIELD			1
#define LT_USE_MUTEXES					1
#define LT_QUEUE_REGISTRY_SIZE			8
#define LT_CHECK_FOR_STACK_OVERFLOW		0
#define LT_USE_RECURSIVE_MUTEXES		1
#define LT_USE_MALLOC_FAILED_HOOK		0
#define LT_USE_APPLICATION_TASK_TAG		0
#define LT_USE_COUNTING_SEMAPHORES		1
#define LT_GENERATE_RUN_TIME_STATS		1


/*********device**********/
#define LT_USING_DEVICE                 1

#if LT_USING_DEVICE == 1
#define LT_DEV_NUM_MAX                  64
#define LT_DEV_LITOS                    1
#endif


/*******lsh shell*********/
#define LT_USING_SHELL                  1

#if LT_USING_SHELL == 1

#define LSH_ENABLE                      1

#define LT_SHELL_MAX_STRING_LEN         128
#define LT_SHELL_HISTORY_ENABLE         1
#define LT_SHELL_MAX_HISTORY_DEPTH      12
#define LT_SHELL_MAX_ARG_NUM            10 

#endif

#ifndef __INLINE
#define __INLINE __inline
#endif

#endif




