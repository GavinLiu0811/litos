#include "controller.h"
#include "flightmode_manager.h"
#include "lsh.h"
#include "uorb.h"
#include "manual.h"
#include "system.h"
#include "board.h"
#include "app_pilink.h"
#include "events.h"

unsigned long long land_status_timestamp;  // cppcheck-suppress misra-c2012-8.4
struct controller_setpoint_s land_setpoint;  // cppcheck-suppress misra-c2012-8.4

static int land_mode_init(void)
{
    return 0;
}

static int land_mode_enter(void)
{
    int i;
    struct controller_mode_s  mode;
    struct flight_mode_data_s fdata;
    
    flightmode_get_data(&fdata);

    lsh_printf("position accuracy is %7.3f %7.3f %7.3f\r\n",fdata.local_pos.position_accuracy.data[0],fdata.local_pos.position_accuracy.data[1],fdata.local_pos.position_accuracy.data[2]);
    float pos_accuracy = vector3f_length(fdata.local_pos.position_accuracy);

    if(pos_accuracy > 4.f){
        lsh_printf("[LAND]Rejected! position is unvalid[%f]\r\n",pos_accuracy);
        return -1;  // cppcheck-suppress misra-c2012-15.5
    }
	
    for(i = 0; i < 3;i++){
        mode.vel_source[i]    = SETPOINT_SOURCE_MANUAL;
        mode.att_source[i]    = SETPOINT_SOURCE_CONTROLLER;
        mode.rate_source[i]   = SETPOINT_SOURCE_CONTROLLER;
        mode.force_source[i]  = SETPOINT_SOURCE_CONTROLLER;
        mode.torque_source[i] = SETPOINT_SOURCE_CONTROLLER;
    }
    mode.att_source[2]        = SETPOINT_SOURCE_MANUAL;
    
    land_setpoint.pos         = fdata.local_pos.pos;
    land_setpoint.vel         = vector3f_init(0,0,0);
    land_setpoint.att.data[2] = fdata.att.eulur.data[2];

    lsh_printf("[POSCTL]set pos sp to:%f %f %f\r\n",land_setpoint.pos.data[0],land_setpoint.pos.data[1],land_setpoint.pos.data[2]);
    
    flightmode_set_controller_mode(&mode);
    flightmode_set_setpoint(&land_setpoint);

    event_send("DTCT_LAND", 0);  // cppcheck-suppress misra-c2012-7.4
    land_status_timestamp = fdata.system.timestamp;

	return 0;
}


static void land_mode_update(float dt)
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

    vel_sp_manual.data[2] = 0.5f;

    /* update pos setpoint by velocity setpoint */
    land_setpoint.pos = vector3f_add(land_setpoint.pos,vector3f_scale(vel_sp_manual,dt));
    land_setpoint.att.data[2] += fdata.manual.channel[3] * 5.f * dt;

    vel_sp = vector3f_minus(land_setpoint.pos,fdata.local_pos.pos);
    vel_sp = vector3f_scale(vel_sp,1.0f);

    for(int i = 0; i < 3;i++){
        vel_sp.data[i] = constrain_float(vel_sp.data[i],-1.f,1.f);
    }

    land_setpoint.vel = vel_sp;
    
    flightmode_set_setpoint(&land_setpoint);

    if(fdata.system.timestamp - land_status_timestamp > 500000ULL){
        land_status_timestamp = fdata.system.timestamp;
        if(fdata.system.land_status == LAND_STATUS_LANDED){
            flightmode_set("STOP");  // cppcheck-suppress misra-c2012-7.4
        }
    }
}

struct flight_mode_s land_mode;  // cppcheck-suppress misra-c2012-8.4

void land_mode_register(void)  // cppcheck-suppress misra-c2012-8.4
{
    land_mode.init   = land_mode_init;
    land_mode.enter  = land_mode_enter;
    land_mode.update = land_mode_update;
    if(flightmode_register(&land_mode,"LAND") != 0)  // cppcheck-suppress misra-c2012-7.4
{
        lsh_printf("failed to register land mode\r\n");
    }
}

