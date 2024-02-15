#ifndef _LITOS_IRQ_H_
#define _LITOS_IRQ_H_

#include "litos_port.h"

#ifdef __cplusplus
extern "C" {
#endif
    
#define IS_IRQ_MASKED()           ((__get_PRIMASK() != 0U) || (__get_BASEPRI() != 0U))
#define IS_IRQ_MODE()             (__get_IPSR() != 0U)  
    
    
#define lt_in_interrupt()      (IS_IRQ_MODE() || (IS_IRQ_MASKED() && (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)))

void lt_enter_interrupt(void);
void lt_exit_interrupt(void);
unsigned char lt_get_interrupt_nest(void);

#ifdef __cplusplus
}
#endif

#endif
