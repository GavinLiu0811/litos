#include "actuator.h"
#include "litos.h"
#include "lsh.h"
#include "hal_typedef.h"
#include "string.h"
#include "controller.h"
#include "uorb.h"
#include "mathlib.h"

void actuator_thread(void *argv)
{
    int pwm_fd = -1;
    struct pwm_data_s pwm;
    struct controller_setpoint_s setpoint;
    
    orb_id_t setpoint_id = orb_subscribe("setpoint"); 
    
    pwm_fd = lt_dev_open("pwm",O_WRONLY);
    
    if(pwm_fd > 0){
        lsh_printf("actuator start\r\n");
    }else{
        lsh_printf("Can't open pwm device\r\n");
    }
    
    pwm.frequency = 400.f;
    pwm.valid_channels = 4;
    
    while(1){
        
        if(orb_copy(setpoint_id,&setpoint,sizeof(setpoint),0) > 0){
            
            setpoint.thrust[3] = constrain_float(setpoint.thrust[3],0.f,1.f);
            
            pwm.duty_cycle[0] = 0.4f + setpoint.thrust[3] * 0.4f;
            pwm.duty_cycle[1] = 0.4f + setpoint.thrust[3] * 0.4f;
            pwm.duty_cycle[2] = 0.4f + setpoint.thrust[3] * 0.4f;
            pwm.duty_cycle[3] = 0.4f + setpoint.thrust[3] * 0.4f;
            
        }else{
            pwm.duty_cycle[0] = 0.4f;
            pwm.duty_cycle[1] = 0.4f;
            pwm.duty_cycle[2] = 0.4f;
            pwm.duty_cycle[3] = 0.4f; 
        }
        
        lt_dev_write(pwm_fd,&pwm,sizeof(pwm),0);
        lt_msleep(10);
    }
}


void actuator_start(void)
{
    lt_thread_create(actuator_thread,(char *)"actuator",1024,NULL,20);
}

int actuator_main(int argc,char *argv[])
{
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("starting actuator\r\n");
        actuator_start();
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}
