#include "controller.h"
#include "commander.h"
#include "lsh.h"
#include "uorb.h"
#include "manual.h"

orb_id_t manual_id = NULL;

int attitude_mode_init(void)
{
    if(manual_id == NULL){
        manual_id = orb_subscribe("manual");
    }
    
    if(manual_id == NULL){
        return -1;
    }
    
    return 0;
}

int attitude_mode_enter(void)
{
    int i;
    struct controller_mode_s mode;
	lsh_printf("attitude enter\r\n");
	
    for(i = 0;i < 3;i++){ 
        mode.att_control_enable[i] = false;
        mode.rate_control_enable[i] = false;
        mode.vel_control_enable[i]  = false;
    }
    
    flightmode_set_controller_mode(&mode);
	return 0;
}

void attitude_mode_update(float dt)
{
    struct controller_setpoint_s setpoint;
    struct manual_cmd_s manual;
    
    
    if(orb_copy(manual_id,&manual,sizeof(manual),0) > 0){
        setpoint.thrust[0] = 0;
        setpoint.thrust[1] = 0;
        setpoint.thrust[2] = 0;
        setpoint.thrust[3] = manual.channel[3];
    }
    
    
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

