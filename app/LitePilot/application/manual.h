#ifndef _MANUAL_H_
#define _MANUAL_H_

#include <stdint.h>


#define   SBUS_CHANNEL_VALUE_MIN    306
#define   SBUS_CHANNEL_VALUE_MAX   1693

enum manual_switch_pos_e{
    MANUAL_SWITCH_POS_ON = 0,
    MANUAL_SWITCH_POS_MID,
    MANUAL_SWITCH_POS_OFF,
};

struct manual_cmd_s{
    float channel[16];
    uint8_t  valid_channles;
    uint64_t timestamp;
    
    enum manual_switch_pos_e mode_switch;
    enum manual_switch_pos_e kill_switch;
};

void manual_thread(void *argv);
void manual_start(void);
int  manual_main(int argc,char *argv[]);


#endif
