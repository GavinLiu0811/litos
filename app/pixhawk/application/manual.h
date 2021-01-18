#ifndef _MANUAL_H_
#define _MANUAL_H_

#include <stdint.h>


#define   SBUS_CHANNEL_VALUE_MIN    306
#define   SBUS_CHANNEL_VALUE_MAX   1693

struct manual_cmd_s{
    float channel[16];
    uint8_t  valid_channles;
    uint64_t timestamp;
};

void manual_thread(void *argv);
void manual_start(void);
int  manual_main(int argc,char *argv[]);


#endif
