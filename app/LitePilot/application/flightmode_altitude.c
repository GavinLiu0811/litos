#include "controller.h"
#include "flightmode_manager.h"
#include "lsh.h"
#include "uorb.h"
#include "manual.h"

int altitude_mode_init(void)
{
    return 0;
}

int altitude_mode_enter(void)
{
    int i;
    struct controller_mode_s mode;
    struct controller_setpoint_s setpoint;
    
    struct flight_mode_data_s fdata;
    
    flightmode_get_data(&fdata);
    
	lsh_printf("ALTHOLD enter\r\n");
	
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
    setpoint.att = vector3f_init(0,0,0);
    setpoint.rate.data[2] = 0;
    setpoint.vel.data[2] =  0;
    
    flightmode_set_setpoint(&setpoint);

	return 0;
}

void altitude_mode_update(float dt)
{
    struct controller_setpoint_s setpoint;
    struct flight_mode_data_s data;
    
    flightmode_get_data(&data);
    
    setpoint.att = vector3f_init(data.manual.channel[0] * 1.2f,data.manual.channel[1] * 1.2f,0);
    setpoint.rate.data[2] = data.manual.channel[3] * 0.8f;
    setpoint.vel.data[2]  = -data.manual.channel[2];
    
    flightmode_set_setpoint(&setpoint);
}

struct flight_mode_s altitude_mode;

void altitude_mode_register(void)
{
    altitude_mode.init   = altitude_mode_init;
    altitude_mode.enter  = altitude_mode_enter;
    altitude_mode.update = altitude_mode_update;
    if(flightmode_register(&altitude_mode,"ALTHOLD") != 0){
        lsh_printf("failed to register ALTHOLD mode\r\n");
    }
}

