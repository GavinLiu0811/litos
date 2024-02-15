#ifndef _MANUAL_H_
#define _MANUAL_H_

#include <stdint.h>
#include <stdbool.h>

#define   SBUS_CHANNEL_VALUE_MIN    306
#define   SBUS_CHANNEL_VALUE_MAX   1693

#define MANUAL_CHANNEL_NUM 16
#define MANUAL_SWITCH_NUM  6
enum manual_switch_pos_e{
    MANUAL_SWITCH_POS_ON = 0,
    MANUAL_SWITCH_POS_MID,
    MANUAL_SWITCH_POS_OFF,
};

struct manual_cmd_s{
    float channel[MANUAL_CHANNEL_NUM];
    uint8_t  valid_channles;
    uint64_t timestamp;
    bool signal_valid;

    enum manual_switch_pos_e switchs[MANUAL_SWITCH_NUM];
    enum manual_switch_pos_e switchs_last_status[MANUAL_SWITCH_NUM];
};

void manual_thread(void *argv);
void manual_start(void);
int  manual_main(int argc,char *argv[]);


#endif
