#include "controller.h"
#include "system.h"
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
	
    for(i = 0;i < 3;i++){ 
        mode.att_control_enable[i] = true;
        mode.rate_control_enable[i] = true;
        mode.vel_control_enable[i]  = false;
    }
    mode.att_control_enable[2] = false;
    flightmode_set_controller_mode(&mode);
	return 0;
}

void attitude_mode_update(float dt)
{
    struct controller_setpoint_s setpoint;
    struct flight_mode_data_s data;
    
    flightmode_get_data(&data);
    
    setpoint.att[0] = data.manual.channel[0] * 0.8f;
    setpoint.att[1] = data.manual.channel[1] * 0.8f;
    setpoint.rate[2] = data.manual.channel[3] * 0.8f;
    setpoint.force[2]  = data.manual.channel[2] * 0.5f + 0.5f;
    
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

