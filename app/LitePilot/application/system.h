#ifndef _SYSTEM_H_
#define _SYSTEM_H_

#include "controller.h"
#include "litos.h"

#define CONTROL_FLIGHTMODE_NUM_MAX   16


#include "manual.h"
#include "att_est.h"

struct flight_mode_data_s{
    struct manual_cmd_s manual;
    struct attitude_s   att;
};


struct flight_mode_s{
    char *name;
    
    int  (*init)(void);
    int  (*enter)(void);
    void (*update)(float dt);
    void (*leave)(void);
};

struct system_status_s{
    bool armed;
};


int  flightmode_register(struct flight_mode_s *mode,char *name);
int  flightmode_set(char *mode_name);
void flightmode_get_current(char *mode);
void flightmode_get_last(char *mode);
void flightmode_set_controller_mode(struct controller_mode_s *mode);
void flightmode_set_setpoint(struct controller_setpoint_s *sp);
void flightmode_get_data(struct flight_mode_data_s *dat);

void system_start(void);
int  system_main(int argc,char *argv[]);

#endif
