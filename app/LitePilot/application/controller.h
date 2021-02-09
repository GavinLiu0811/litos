#ifndef _CONTROLLER_H_
#define _CONTROLLER_H_

#include <stdbool.h>
#include <stdint.h>
#include <vector.h>

struct controller_mode_s{
   bool pos_control_enable[3];
   bool vel_control_enable[3];
   bool acc_control_enable[3];
   bool att_control_enable[3];
   bool rate_control_enable[3];
};

struct controller_setpoint_s{
    float pos[3];
    float vel[3];
    float acc[3];
    float att[3];
    float rate[3];
    float force[3];
    float torque[3];
};

struct actuator_control_s{
    float channel[8];
    uint64_t timestamp;
};

void controller_start(void);
int  controller_main(int argc,char *argv[]);
    
#endif

