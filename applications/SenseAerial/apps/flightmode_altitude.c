#include "controller.h"
#include "flightmode_manager.h"
#include "lsh.h"
#include "uorb.h"
#include "manual.h"
#include "system.h"
#include "board.h"
#include <string.h>

/* External declaration visible before definition */
extern void altitude_mode_register(void);

static int altitude_mode_init(void)
{
    return 0;
}

static int altitude_mode_enter(void)
{
    int i;
    struct controller_mode_s mode;
    struct controller_setpoint_s setpoint;
    char curr_mode[LT_MAX_OBJ_NAME_LEN];
    struct flight_mode_data_s fdata;
    
    flightmode_get_data(&fdata);

    if(fdata.local_pos.position_accuracy.data[2] > 2.f){
        lsh_printf("[ALTHOLD]Rejected! altitude is unvalid\r\n");
        return -1;  // cppcheck-suppress misra-c2012-15.5
    }

    flightmode_get_current(curr_mode);

    if(strncmp(curr_mode,"TAKEOFF",7) != 0){
     	flightmode_reset_att_controller();
        flightmode_reset_throttle(30.f);
        lt_msleep(100);
    }
	
    for(i = 0; i < 3;i++){
        mode.att_source[i] = SETPOINT_SOURCE_MANUAL;
        mode.rate_source[i] = SETPOINT_SOURCE_CONTROLLER;
        mode.torque_source[i] = SETPOINT_SOURCE_CONTROLLER;
        mode.force_source[i]  = SETPOINT_SOURCE_MANUAL;
    }
    mode.rate_source[2]  = SETPOINT_SOURCE_MANUAL;
    mode.force_source[2] = SETPOINT_SOURCE_CONTROLLER;
    mode.vel_source[2]   = SETPOINT_SOURCE_MANUAL;
    
    flightmode_set_controller_mode(&mode);

    setpoint.att = vector3f_init(fdata.manual.channel[0] * MANUAL_ATT_MAX,fdata.manual.channel[1] * MANUAL_ATT_MAX,0);
    setpoint.rate.data[2] =  fdata.manual.channel[3] * 5.f;
    setpoint.vel.data[2]  = -fdata.manual.channel[2] * 2.f;
    
    flightmode_set_setpoint(&setpoint);

	return 0;
}

static void altitude_mode_update(float dt)
{
    (void)dt;
    struct controller_setpoint_s setpoint;
    struct flight_mode_data_s fdata;
    
    flightmode_get_data(&fdata);

    if(fdata.local_pos.position_accuracy.data[2] > 2.f){
        char stop_mode[] = "STOP";  // cppcheck-suppress misra-c2012-7.4
        (void)flightmode_set(stop_mode);
        lsh_printf("[ALTHOLD]vel unvalid, switch to STOP mode\r\n");
    }
    
    setpoint.att = vector3f_init(fdata.manual.channel[0] * MANUAL_ATT_MAX,fdata.manual.channel[1] * MANUAL_ATT_MAX,0);
    setpoint.rate.data[2] =  fdata.manual.channel[3] * 5.f;
    setpoint.vel.data[2]  = -fdata.manual.channel[2] * 2.f;
    
    flightmode_set_setpoint(&setpoint);
}

struct flight_mode_s altitude_mode;  // cppcheck-suppress misra-c2012-8.4

void altitude_mode_register(void)  // cppcheck-suppress misra-c2012-8.7
{
    altitude_mode.init   = altitude_mode_init;
    altitude_mode.enter  = altitude_mode_enter;
    altitude_mode.update = altitude_mode_update;
    char althold_name[] = "ALTHOLD";  // cppcheck-suppress misra-c2012-7.4
    if(flightmode_register(&altitude_mode,althold_name) != 0){
        lsh_printf("failed to register ALTHOLD mode\r\n");
    }
}

