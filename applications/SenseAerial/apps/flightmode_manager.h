#ifndef _FMODE_MANAGER_H_
#define _FMODE_MANAGER_H_

/***********************************************
 * 
 * 
 *      How to add a new flight mode.
 * 
 *      1.implement 3 necessary actions
 * 
 *      xxx_init()
 *      xxx_enter()
 *      xxx_update(float dt)
 * 
 *      xxx_init() is used to initialize the mode, it will be called once at first time entering the mode.
 *      xxx_enter() will be called everytime entering the mode, this function is used to check if necessary data and status is ok.
 *      xxx_update() will be called every control cycle. it's used to implement control and function logic.
 * 
 *      2. create mode describe structure: struct flight_mode_s xxx_mode, and fill it with actions above.
 * 
 *      3. register xxx_mode into flight mode manager with api flightmode_register, don't forget to give it a name.
 * 
 * 
 * 
 * 
 * ***********************************************/


#include "controller.h"
#include "manual.h"
#include "attitude_estimator.h"
#include "position_estimator.h"
#include "system.h"
#include "litos_config.h"
#include "pilink_pilot.h"

#define FLIGHTMODE_NUM_MAX  10

struct flight_mode_data_s{
    struct manual_cmd_s                 manual;
    struct attitude_s                   att;
    struct inav_local_pos_s             local_pos;
    struct system_status_s              system;
    struct pilink_pilot_setpoint_s      ex_pos_sp;
};

struct flight_mode_s{
    char name[LT_MAX_OBJ_NAME_LEN];
    
    int  (*init)(void);
    int  (*enter)(void);
    void (*update)(float dt);
    void (*leave)(void);

    bool inited;
};

int  flightmode_register(struct flight_mode_s *mode,char *name);
int  flightmode_set(char *mode_name);
void flightmode_get_current(char *mode);
void flightmode_get_last(char *mode);
void flightmode_set_controller_mode(struct controller_mode_s *mode);
void flightmode_set_setpoint(struct controller_setpoint_s *sp);
void flightmode_get_data(struct flight_mode_data_s *dat);
void flightmode_reset_att_controller(void);
void flightmode_reset_pos_controller(void);
void flightmode_reset_throttle(float thr);
void flightmode_start(void);

#endif
