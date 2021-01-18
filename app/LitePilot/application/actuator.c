#include "actuator.h"
#include "litos.h"
#include "lsh.h"
#include "hal_typedef.h"
#include "string.h"

void actuator_thread(void *argv)
{
    int pwm_fd = -1;
    struct pwm_data_s pwm;
    
    pwm_fd = lt_dev_open("pwm",O_WRONLY);
    
    if(pwm_fd > 0){
        lsh_printf("actuator start\r\n");
    }else{
        lsh_printf("Can't open pwm device\r\n");
    }
    
    pwm.frequency = 400.f;
    pwm.valid_channels = 4;
    
    while(1){
        pwm.duty_cycle[0] = 0.4f;
        pwm.duty_cycle[1] = 0.5f;
        pwm.duty_cycle[2] = 0.6f;
        pwm.duty_cycle[3] = 0.7f; 
        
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
