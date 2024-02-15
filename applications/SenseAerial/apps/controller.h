#ifndef _CONTROLLER_H_
#define _CONTROLLER_H_

#include <stdbool.h>
#include <stdint.h>
#include <vector.h>

enum setpoint_source_e{
    SETPOINT_SOURCE_CONTROLLER = 0,
    SETPOINT_SOURCE_MANUAL,
};

struct controller_mode_s{
   enum setpoint_source_e vel_source[3];
   enum setpoint_source_e acc_source[3];
   enum setpoint_source_e att_source[3];
   enum setpoint_source_e rate_source[3];
   enum setpoint_source_e force_source[3];
   enum setpoint_source_e torque_source[3];
};

struct controller_setpoint_s{
    uint64_t timestamp;
    struct vector3f_s pos;
    struct vector3f_s vel;
    struct vector3f_s acc;
    struct vector3f_s att;
    struct vector3f_s rate;
    struct vector3f_s force;
    struct vector3f_s torque;
};

struct actuator_control_s{
    float channel[8];
    uint64_t timestamp;
};

void controller_start(void);
int  controller_main(int argc,char *argv[]);
    
#endif

