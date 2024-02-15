#include "controller.h"
#include "flightmode_manager.h"
#include "lsh.h"


int stop_mode_init(void)
{
    return 0;
}

int stop_mode_enter(void)
{
    int i;
    struct controller_mode_s mode;
	
    for(i = 0; i < 3;i++){
        mode.torque_source[i] = SETPOINT_SOURCE_MANUAL;
        mode.force_source[i]  = SETPOINT_SOURCE_MANUAL;
    }

    struct controller_setpoint_s setpoint;
    
    setpoint.torque = vector3f_init(0,0,0);
    setpoint.force  = vector3f_init(0,0,0);
    
    flightmode_set_setpoint(&setpoint);
    flightmode_set_controller_mode(&mode);
	return 0;
}

void stop_mode_update(float dt)
{
    int i;
    struct controller_setpoint_s setpoint;
    
    setpoint.torque = vector3f_init(0,0,0);
    setpoint.force  = vector3f_init(0,0,0);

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

