#include "controller.h"
#include "flightmode_manager.h"
#include "lsh.h"
#include "uorb.h"
#include "manual.h"
#include "system.h"
#include "board.h"
#include <stdbool.h>
#include <string.h>
#include "position_estimator.h"
#include "app_pilink.h"


#define TAKEOFF_ACCEL_THRESHOLD 0.3f    /*  50% throttle*/
#define TAKEOFF_ACCEL_TIME      1.0f    /*  2 seconds */
#define TAKEOFF_ALT            -1.0f
#define TAKEOFF_SPEED_MAX       0.5f

static float takeoff_timer = 0.0f;
struct controller_setpoint_s takeoff_setpoint;

int takeoff_mode_check(void)
{
	struct flight_mode_data_s fdata;

    flightmode_get_data(&fdata);

    if(fdata.local_pos.position_accuracy.data[0] > 1.f){
        return -1;
    }

    if(fdata.local_pos.position_accuracy.data[1] > 1.f){
        return -1;
    }

    if(fdata.local_pos.position_accuracy.data[2] > 1.f){
        return -1;
    }
	
	return 0;
}

int takeoff_mode_init(void)
{
	return 0;
}


int takeoff_mode_enter(void)
{
    char curr_mode[LT_MAX_OBJ_NAME_LEN];
    int i;
    struct controller_mode_s mode;
    struct controller_setpoint_s setpoint;    
    struct flight_mode_data_s fdata;

    flightmode_get_current(curr_mode);
    if(strncmp(curr_mode,"STOP",4) != 0){
     	pilink_log_and_print("Rejected,Drone is already in the air\r\n");
    	return -1;
    }

    if(takeoff_mode_check() != 0){
        return -1;
    }

    for(i = 0; i < 3;i++){
        mode.vel_source[i] = SETPOINT_SOURCE_MANUAL;
        mode.att_source[i] = SETPOINT_SOURCE_CONTROLLER;
        mode.rate_source[i] = SETPOINT_SOURCE_CONTROLLER;
        mode.torque_source[i] = SETPOINT_SOURCE_CONTROLLER;
        mode.force_source[i]  = SETPOINT_SOURCE_CONTROLLER;
    }
    mode.att_source[2]  = SETPOINT_SOURCE_MANUAL;
    
    flightmode_set_controller_mode(&mode);
    flightmode_get_data(&fdata);

    takeoff_setpoint.pos = fdata.local_pos.pos;
    takeoff_setpoint.pos.data[2] += TAKEOFF_ALT;
    takeoff_setpoint.vel = vector3f_init(0,0,0);
    takeoff_setpoint.att.data[2] = fdata.att.eulur.data[2];

    flightmode_set_setpoint(&setpoint);

    takeoff_timer = 0.0f;

    if(fdata.system.armed == true){
        pilink_log_and_print("[FMODE]Takeoff start\r\n");
        pilink_log_and_print("[FMODE]Takeoff to %6.2f %6.2f %6.2f\r\n", \
                takeoff_setpoint.pos.data[0], takeoff_setpoint.pos.data[1], takeoff_setpoint.pos.data[2]);
        flightmode_reset_att_controller();
        flightmode_reset_throttle(30.f);
        lt_msleep(50);
        return 0;
    }else{
        pilink_log_and_print("[FMODE] Rejected, Arm first\r\n");
        return -1;
    }

    return -1;
}

void takeoff_mode_update(float dt)
{
    int err;
	bool abort_takeoff = false;
    struct flight_mode_data_s fdata;

    flightmode_get_data(&fdata);

    /****  consider it carefully ****/
    if(vector3f_length(fdata.local_pos.position_accuracy) > 5.f){
        flightmode_set("STOP");
        pilink_log_and_print("[POSCTL]vel unvalid, switch to STOP mode\r\n");
    }

    takeoff_setpoint.vel = vector3f_minus(takeoff_setpoint.pos,fdata.local_pos.pos);
    takeoff_setpoint.vel = vector3f_scale(takeoff_setpoint.vel,0.7f);
    
    if(fabs(takeoff_setpoint.vel.data[2] - fdata.local_pos.vel.data[2]) > TAKEOFF_SPEED_MAX){
        takeoff_setpoint.vel.data[2] = fdata.local_pos.vel.data[2] - TAKEOFF_SPEED_MAX;
    }

    if(takeoff_setpoint.vel.data[2] < -TAKEOFF_SPEED_MAX){
        takeoff_setpoint.vel.data[2] = -TAKEOFF_SPEED_MAX;
    }

    flightmode_set_setpoint(&takeoff_setpoint);

    if(fabs(takeoff_setpoint.pos.data[2] - fdata.local_pos.pos.data[2]) < 0.1f){
        abort_takeoff = true;
    }

    if(abort_takeoff){
        pilink_log_and_print("Takeoff Aborted\r\n");
        flightmode_set("POSCTL");
    }
}

struct flight_mode_s takeoff_mode;

void takeoff_mode_register(void)
{
    takeoff_mode.init   = takeoff_mode_init;
    takeoff_mode.enter  = takeoff_mode_enter;
    takeoff_mode.update = takeoff_mode_update;
    if(flightmode_register(&takeoff_mode,"TAKEOFF") != 0){
        lsh_printf("[FMODE]failed to register TAKEOFF mode\r\n");
    }
}