#ifndef __HR_TIMER_H_
#define __HR_TIMER_H_

#include <stdint.h>

void     hrtimer_init(void);
uint64_t hrtimer_get_us(void);
uint64_t hrtimer_elapse_time(uint64_t start);
void     mdelay(uint32_t ms);

#endif
