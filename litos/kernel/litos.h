#ifndef _LITOS_H_
#define _LITOS_H_

#include "litos_config.h"
#include "litos_port.h"


#include "thread.h"
#include "mm.h"
#include "ipc.h"
#include "irq.h"

#if LT_USING_DEVICE == 1
#include "vfs.h"
#include "device.h"
#include "spi.h"
#include "i2c.h"
#include "serial.h"
#endif

/* time */
#ifdef __cplusplus
extern "C" {
#endif
unsigned int lt_get_tick_count(void);
#ifdef __cplusplus
}
#endif


#endif
