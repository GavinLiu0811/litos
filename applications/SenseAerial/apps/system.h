#ifndef _SYSTEM_H_
#define _SYSTEM_H_

#include "controller.h"
#include "litos.h"
#include "land_detector.h"

#define CONTROL_FLIGHTMODE_NUM_MAX   16

enum emergency_event_e{
    EMERGENCY_ATT_OUT_OF_CTRL = 1,
    EMERGENCY_TEMP_HIGH,
    EMERGENCY_TEMP_LOW,
};


enum system_working_mode_e{
    STSTEM_WORKING_MODE_NORMAL = 1,
    STSTEM_WORKING_MODE_HITL,
};


struct system_status_s{
    unsigned long long timestamp;
    enum land_status_e land_status;
    enum land_reason_e land_reason;
	enum system_working_mode_e working_mode;
    bool armed;
};


void system_start(void);
int  system_main(int argc,char *argv[]);

#endif
