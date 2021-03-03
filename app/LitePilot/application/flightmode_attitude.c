#include "controller.h"
#include "flightmode_manager.h"
#include "lsh.h"
#include "uorb.h"
#include "manual.h"

int attitude_mode_init(void)
{
    return 0;
}

int attitude_mode_enter(void)
{
    int i;
    struct controller_mode_s mode;
	lsh_printf("attitude enter\r\n");
	
    for(i = 0; i < 3;i++){
        mode.att_source[i] = SETPOINT_SOURCE_MANUAL;
        mode.rate_source[i] = SETPOINT_SOURCE_CONTROLLER;
        mode.torque_source[i] = SETPOINT_SOURCE_CONTROLLER;
        mode.force_source[i]  = SETPOINT_SOURCE_MANUAL;
    }
    mode.rate_source[2] = SETPOINT_SOURCE_MANUAL;
    flightmode_set_controller_mode(&mode);
	return 0;
}

void attitude_mode_update(float dt)
{
    struct controller_setpoint_s setpoint;
    struct flight_mode_data_s data;
    
    flightmode_get_data(&data);
    
    setpoint.att = vector3f_init(data.manual.channel[0] * 1.2f,data.manual.channel[1] * 1.2f,0);
    setpoint.rate.data[2]   = data.manual.channel[3] * 0.8f;
    setpoint.force.data[2]  = -(data.manual.channel[2] * 0.5f + 0.5f);
    
    flightmode_set_setpoint(&setpoint);
}

struct flight_mode_s attitude_mode;

void attitude_mode_register(void)
{
    attitude_mode.init   = attitude_mode_init;
    attitude_mode.enter  = attitude_mode_enter;
    attitude_mode.update = attitude_mode_update;
    if(flightmode_register(&attitude_mode,"ATTITUDE") != 0){
        lsh_printf("failed to register attitude mode\r\n");
    }
}

