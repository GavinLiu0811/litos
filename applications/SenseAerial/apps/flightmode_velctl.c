#include "controller.h"
#include "flightmode_manager.h"
#include "lsh.h"
#include "uorb.h"
#include "manual.h"
#include "system.h"
#include "board.h"
#include "vector.h"
#include "app_pilink.h"
#include "events.h"
#include <string.h>

enum velctl_mode_e{
    VEL_MODE_MANUAL = 0,
    VEL_MODE_AUTO,
};

enum velctl_mode_e velctl_sp_mode;  // cppcheck-suppress misra-c2012-8.4

static int velctl_mode_init(void)
{
    return 0;
}

static int velctl_mode_enter(void)
{
    int i;
    struct controller_mode_s mode;
    struct controller_setpoint_s setpoint;
    char curr_mode[LT_MAX_OBJ_NAME_LEN];
    struct flight_mode_data_s fdata;
    
    flightmode_get_data(&fdata);

    if(vector3f_length(fdata.local_pos.position_accuracy) > 3.f){
        lsh_printf("[VELCTL]Rejected! position is unvalid\r\n");
        return -1;  // cppcheck-suppress misra-c2012-15.5
    }

    if(vector3f_length(fdata.local_pos.vel) > 2.f){
        lsh_printf("velocity is unvalid now\r\n");
        return -1;  // cppcheck-suppress misra-c2012-15.5
    }

    flightmode_get_current(curr_mode);

    if(strncmp(curr_mode,"TAKEOFF",7) != 0){
     	flightmode_reset_att_controller();
        flightmode_reset_throttle(30.f);
        lt_msleep(100);
    };
    flightmode_reset_throttle(10.f);
	
    for(i = 0; i < 3;i++){
        mode.vel_source[i] = SETPOINT_SOURCE_MANUAL;
        mode.att_source[i] = SETPOINT_SOURCE_CONTROLLER;
        mode.rate_source[i] = SETPOINT_SOURCE_CONTROLLER;
        mode.torque_source[i] = SETPOINT_SOURCE_CONTROLLER;
        mode.force_source[i]  = SETPOINT_SOURCE_CONTROLLER;
    }
    mode.rate_source[2]  = SETPOINT_SOURCE_MANUAL;
    
    flightmode_set_controller_mode(&mode);

    setpoint.vel = vector3f_init(-fdata.manual.channel[1] * 2.f,fdata.manual.channel[0] * 2.f,-fdata.manual.channel[2] * 2.f);

    struct vector3f_s ey = {0.f,0.f,fdata.att.eulur.data[2]};  // cppcheck-suppress misra-c2012-9.2
    struct quaternion_s qy = Q_from_eulur(ey);
    setpoint.vel = Q_rotate(setpoint.vel,Q_inverse(qy));

    setpoint.rate.data[2] =  fdata.manual.channel[3] * 5.f;
    
    flightmode_set_setpoint(&setpoint);

	return 0;
}

static void velctl_mode_update(float dt)
{
    struct controller_setpoint_s setpoint;
    struct flight_mode_data_s fdata;
    int eparam;
    
    (void)dt;
    flightmode_get_data(&fdata);

    for(int i = 0;i < 3; i++){
        if((fdata.manual.channel[i] < 0.1f) && (fdata.manual.channel[i] > -0.1f)){
            fdata.manual.channel[i] = 0.f;
        }
    }

    if(vector3f_length(fdata.local_pos.position_accuracy) > 3.f){
        flightmode_set("STOP");  // cppcheck-suppress misra-c2012-7.4
        lsh_printf("[VELCTL]vel unvalid, switch to STOP mode\r\n");
    }

    if(event_recv("SwitchC",&eparam) != 0){  // cppcheck-suppress misra-c2012-7.4
        if(eparam == MANUAL_SWITCH_POS_ON){  // cppcheck-suppress misra-c2012-10.4
            velctl_sp_mode = VEL_MODE_AUTO;
            lsh_printf("vel mode switched to AUTO\r\n");
        }else{
            velctl_sp_mode = VEL_MODE_MANUAL;
            lsh_printf("vel mode switched to MANUAL\r\n");
        }
        event_delete("SwitchC");  // cppcheck-suppress misra-c2012-7.4
    }
    
    if(velctl_sp_mode == VEL_MODE_AUTO){
        setpoint.vel = vector3f_from_array(fdata.ex_pos_sp.vel);
        setpoint.rate.data[2] =  fdata.manual.channel[3] * 5.f;
    }else{        
        setpoint.vel = vector3f_init(-fdata.manual.channel[1] * 2.f,fdata.manual.channel[0] * 2.f,-fdata.manual.channel[2] * 2.f);
        setpoint.rate.data[2] =  fdata.manual.channel[3] * 5.f;
    }
    
    flightmode_set_setpoint(&setpoint);
}

struct flight_mode_s velctl_mode;  // cppcheck-suppress misra-c2012-8.4

void velctl_mode_register(void)  // cppcheck-suppress misra-c2012-8.4
{
    velctl_mode.init   = velctl_mode_init;
    velctl_mode.enter  = velctl_mode_enter;
    velctl_mode.update = velctl_mode_update;
    if(flightmode_register(&velctl_mode,"VELCTL") != 0)  // cppcheck-suppress misra-c2012-7.4
    {
        lsh_printf("failed to register VELCTL mode\r\n");
    }
}

