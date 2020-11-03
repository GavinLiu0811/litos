#ifndef _LITOS_IRQ_H_
#define _LITOS_IRQ_H_

#include "litos_port.h"

#ifdef __cplusplus
extern "C" {
#endif

void lt_enter_interrupt(void);
void lt_exit_interrupt(void);
unsigned char lt_get_interrupt_nest(void);
int lt_in_interrupr(void);

#ifdef __cplusplus
}
#endif

#endif
