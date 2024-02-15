#ifndef _LITOS_H_
#define _LITOS_H_

#include "litos_config.h"
#include "litos_port.h"


#include "thread.h"
#include "mm.h"
#include "ipc.h"
#include "irq.h"

#if LT_USING_DEVICE == 1
#include "device.h"
#include "spi.h"
#include "i2c.h"
#include "serial.h"
#endif


#ifdef __cplusplus
extern "C" {
#endif


/***** interrupt *****/
void lt_enter_interrupt(void);
void lt_exit_interrupt(void);
unsigned char lt_get_interrupt_nest(void);
int  lt_in_interrupr(void);
unsigned int  lt_get_tick_count(void);


#ifdef __cplusplus
}
#endif

#endif
