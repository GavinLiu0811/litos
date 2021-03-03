#ifndef _SYSTEM_H_
#define _SYSTEM_H_

#include "controller.h"
#include "litos.h"

#define CONTROL_FLIGHTMODE_NUM_MAX   16


struct system_status_s{
    bool armed;
};


void system_start(void);
int  system_main(int argc,char *argv[]);

#endif
