#include "controller.h"
#include "flightmode_manager.h"
#include "lsh.h"
#include "uorb.h"
#include "manual.h"
#include "events.h"
#include "vector.h"
#include "system.h"
#include "board.h"
#include <string.h>

static int attitude_mode_init(void)
{
    return 0;
}

static int attitude_mode_enter(void)
{
    int i;
    struct controller_mode_s mode;
	char curr_mode[LT_MAX_OBJ_NAME_LEN];
    struct flight_mode_data_s data;
    
    flightmode_get_data(&data);


	flightmode_get_current(curr_mode);
    if(strncmp(curr_mode,"STOP",4) != 0){
     	if(data.manual.channel[2] > -0.8f){
			lsh_printf("ATT Rejected! throttle is not low\r\n");
			return -1;  // cppcheck-suppress misra-c2012-15.5
		}
    }

    for(i = 0; i < 3;i++){
        mode.att_source[i] = SETPOINT_SOURCE_MANUAL;
        mode.rate_source[i] = SETPOINT_SOURCE_CONTROLLER;
        mode.torque_source[i] = SETPOINT_SOURCE_CONTROLLER;
        mode.force_source[i]  = SETPOINT_SOURCE_MANUAL;
    }
    mode.rate_source[2] = SETPOINT_SOURCE_MANUAL;

    flightmode_reset_att_controller();
    lt_msleep(100);
    flightmode_set_controller_mode(&mode);
	return 0;
}

static void attitude_mode_update(float dt)
{
    struct controller_setpoint_s setpoint;
    struct flight_mode_data_s data;
    
    (void)dt;
    flightmode_get_data(&data);
    
    setpoint.att = vector3f_init(data.manual.channel[0] * MANUAL_ATT_MAX,data.manual.channel[1] * MANUAL_ATT_MAX,0);
    setpoint.rate.data[2]   =   data.manual.channel[3] * 5.f;
    setpoint.force.data[2]  = -((data.manual.channel[2] * 0.5f) + 0.5f);
    
    flightmode_set_setpoint(&setpoint);
}

struct flight_mode_s attitude_mode;  // cppcheck-suppress misra-c2012-8.4

void attitude_mode_register(void)  // cppcheck-suppress misra-c2012-8.4
{
    attitude_mode.init   = attitude_mode_init;
    attitude_mode.enter  = attitude_mode_enter;
    attitude_mode.update = attitude_mode_update;
    if(flightmode_register(&attitude_mode,"ATTITUDE") != 0)  // cppcheck-suppress misra-c2012-7.4
{
        lsh_printf("failed to register attitude mode\r\n");
    }
}

