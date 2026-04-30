#include "controller.h"
#include "flightmode_manager.h"
#include "lsh.h"
#include "uorb.h"
#include "manual.h"
#include "system.h"
#include "board.h"
#include "app_pilink.h"
#include <string.h>

struct controller_setpoint_s posctl_setpoint;  // cppcheck-suppress misra-c2012-8.4


static int posctl_mode_init(void)
{
    return 0;
}

static int posctl_mode_enter(void)
{
    int i;
    struct controller_mode_s mode;
    char curr_mode[LT_MAX_OBJ_NAME_LEN];
    struct flight_mode_data_s fdata;
    
    flightmode_get_data(&fdata);

    lsh_printf("position accuracy is %7.3f %7.3f %7.3f\r\n",fdata.local_pos.position_accuracy.data[0],fdata.local_pos.position_accuracy.data[1],fdata.local_pos.position_accuracy.data[2]);
    float pos_accuracy = vector3f_length(fdata.local_pos.position_accuracy);

    if(pos_accuracy > 4.f){
        lsh_printf("[POSCTL]Rejected! position is unvalid[%f]\r\n",pos_accuracy);
        return -1;  // cppcheck-suppress misra-c2012-15.5
    }

    if(vector3f_length(fdata.local_pos.vel) > 2.f){
        lsh_printf("[POSCTL]velocity is unvalid now\r\n");
        return -1;  // cppcheck-suppress misra-c2012-15.5
    }

    flightmode_get_current(curr_mode);

    if(strncmp(curr_mode,"TAKEOFF",7) != 0){
     	flightmode_reset_att_controller();
        //flightmode_reset_pos_controller();
        flightmode_reset_throttle(30.f);
        lt_msleep(100);
    };
	
    for(i = 0; i < 3;i++){
        mode.vel_source[i] = SETPOINT_SOURCE_MANUAL;
        mode.att_source[i] = SETPOINT_SOURCE_CONTROLLER;
        mode.rate_source[i] = SETPOINT_SOURCE_CONTROLLER;
        mode.torque_source[i] = SETPOINT_SOURCE_CONTROLLER;
        mode.force_source[i]  = SETPOINT_SOURCE_CONTROLLER;
    }
    mode.att_source[2]  = SETPOINT_SOURCE_MANUAL;
    
    flightmode_set_controller_mode(&mode);

    posctl_setpoint.pos = fdata.local_pos.pos;
    posctl_setpoint.vel = vector3f_init(0,0,0);
    posctl_setpoint.att.data[2] = fdata.att.eulur.data[2];

    lsh_printf("[POSCTL]set pos sp to:%f %f %f\r\n",posctl_setpoint.pos.data[0],posctl_setpoint.pos.data[1],posctl_setpoint.pos.data[2]);
    
    flightmode_set_setpoint(&posctl_setpoint);

	return 0;
}


static void posctl_mode_update(float dt)
{
    struct flight_mode_data_s fdata;
    struct vector3f_s vel_sp;
    
    (void)dt;
    flightmode_get_data(&fdata);

    /****  consider it carefully ****/
    if(vector3f_length(fdata.local_pos.position_accuracy) > 5.f){
        flightmode_set("STOP");  // cppcheck-suppress misra-c2012-7.4
        lsh_printf("[POSCTL]vel unvalid, switch to STOP mode\r\n");
    }

    /* generate velocity setpoint in ned frame by manual command */

    /*  deadzone */
    for(int i = 0;i < 4; i++){
        if((fdata.manual.channel[i] < 0.1f) && (fdata.manual.channel[i] > -0.1f)){
            fdata.manual.channel[i] = 0.f;
        }
    }

    struct vector3f_s vel_sp_manual = vector3f_init(-fdata.manual.channel[1] * 2.f,fdata.manual.channel[0] * 2.f,-fdata.manual.channel[2] * 2.f);  // cppcheck-suppress misra-c2012-9.3
    struct vector3f_s ev = {0.f,0.f,fdata.att.eulur.data[2]};  // cppcheck-suppress misra-c2012-9.2
    vel_sp_manual = Q_rotate(vel_sp_manual,Q_from_eulur(ev));

    /* update pos setpoint by velocity setpoint */
    posctl_setpoint.pos = vector3f_add(posctl_setpoint.pos,vector3f_scale(vel_sp_manual,dt));
    posctl_setpoint.att.data[2] += fdata.manual.channel[3] * 5.f * dt;

    vel_sp = vector3f_minus(posctl_setpoint.pos,fdata.local_pos.pos);
    vel_sp = vector3f_scale(vel_sp,1.0f);

    /*  feedforward speed */
    vel_sp = vector3f_add(vector3f_scale(vel_sp,0.5f), vector3f_scale(vel_sp_manual,0.3f));

    for(int i = 0; i < 3;i++){
        vel_sp.data[i] = constrain_float(vel_sp.data[i],-1.f,1.f);
    }

    posctl_setpoint.vel = vel_sp;
    
    flightmode_set_setpoint(&posctl_setpoint);
}

struct flight_mode_s posctl_mode;  // cppcheck-suppress misra-c2012-8.4

void posctl_mode_register(void)  // cppcheck-suppress misra-c2012-8.4
{
    posctl_mode.init   = posctl_mode_init;
    posctl_mode.enter  = posctl_mode_enter;
    posctl_mode.update = posctl_mode_update;
    if(flightmode_register(&posctl_mode,"POSCTL") != 0)  // cppcheck-suppress misra-c2012-7.4
{
        lsh_printf("failed to register posctl mode\r\n");
    }
}

