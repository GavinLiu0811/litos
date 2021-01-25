#include "controller.h"
#include "commander.h"
#include "lsh.h"


int stop_mode_init(void)
{
    return 0;
}

int stop_mode_enter(void)
{
    struct controller_mode_s mode;
	lsh_printf("stop_init\r\n");
	
    
    mode.rate_control_enable[0] = false;
    mode.rate_control_enable[1] = false;
    mode.rate_control_enable[2] = false;
    mode.vel_control_enable[2]  = false;
    
    
    flightmode_set_controller_mode(&mode);
	return 0;
}

void stop_mode_update(float dt)
{
    struct controller_setpoint_s setpoint;
    
    setpoint.thrust[0] = 0;
    setpoint.thrust[1] = 0;
    setpoint.thrust[2] = 0;
    setpoint.thrust[3] = 0;
    
    flightmode_set_setpoint(&setpoint);
}

struct flight_mode_s stop_mode;

void stop_mode_register(void)
{
    stop_mode.init   = stop_mode_init;
    stop_mode.enter  = stop_mode_enter;
    stop_mode.update = stop_mode_update;
    if(flightmode_register(&stop_mode,"STOP") != 0){
        lsh_printf("failed to register STOP mode\r\n");
    }
}

