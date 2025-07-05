#ifndef _LITOS_CONFIG_H_
#define _LITOS_CONFIG_H_

#include <stdint.h>
#include <stdbool.h>

extern uint32_t SystemCoreClock;


/*********kernel**********/

#define LT_CPU_CLOCK_HZ					( SystemCoreClock )
#define LT_TICK_RATE_HZ					((TickType_t)1000)
#define LT_MINIMAL_STACK_SIZE			((uint16_t)256)
#define LT_TOTAL_HEAP_SIZE				((size_t)(80 * 1024))
#define LT_MAX_OBJ_NAME_LEN				( 20 )
#define LT_MAX_PRIORITIES               ( 32 )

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




