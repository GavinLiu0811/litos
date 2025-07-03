#ifndef __HR_TIMER_H_
#define __HR_TIMER_H_

#include <stdint.h>

struct timeval{
    unsigned int tv_sec;
    unsigned int tv_msec;
};

struct dateval{
    unsigned int  year;
    unsigned char month;
    unsigned char day;
    unsigned char hour;
    unsigned char min;
    unsigned char sec;
};

void     hrtimer_init(void);
void     mdelay(uint32_t ms);
void     hrtimer_set_sec_offset(unsigned int sec);
unsigned int hrtimer_get_sec_offset(void);

struct timeval hrtimer_get_time(void);
struct dateval hrtimer_get_date(void);
struct dateval hrtimer_time_to_date(struct timeval tv);
struct timeval hrtimer_date_to_time(struct dateval dv);

unsigned long long  hrtimer_get_us(void);

#endif
