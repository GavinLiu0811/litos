#include "actuator.h"
#include "litos.h"
#include "lsh.h"
#include "hal_typedef.h"
#include "string.h"
#include "controller.h"
#include "uorb.h"
#include "mathlib.h"
#include "system.h"

/*
 *    mix_matrix map
 *   ------------------------------------------------------------------------------
 *         -       | torque x | torque y | torque z | force z | force y | force x   
 *   --------------+----------+----------+----------+---------+---------+----------
 *   pwm channel 0 |    w00   |    w01   |   w02    |    w03  |   w04   |   w05    
 *   --------------+----------+----------+----------+---------+---------+----------
 *   pwm channel 1 |    w10   |    w11   |   w12    |    w13  |   w14   |   w15    
 *   --------------+----------+----------+----------+---------+---------+----------
 *   pwm channel 2 |    w20   |    w21   |   w22    |    w23  |   w24   |   w25    
 *   --------------+----------+----------+----------+---------+---------+----------
 *   pwm channel 3 |    w30   |    w31   |   w32    |    w33  |   w34   |   w35    
 *   --------------+----------+----------+----------+---------+---------+----------
 *   pwm channel 4 |    w40   |    w41   |   w42    |    w43  |   w44   |   w45    
 *   --------------+----------+----------+----------+---------+---------+----------
 *   pwm channel 5 |    w50   |    w51   |   w52    |    w53  |   w54   |   w55    
 *   ------------------------------------------------------------------------------
 *   
 *   for each pwm channel x, output x = wx0 * torque x + wx1 * torque y + wx2 * torque z + wx3 * force x + wx4 * force y + wx5 * force z.
 *
 *   note: in multicoper mode, roll means torque x, pitch means torque y, yaw means torque z, throttle means force z. 
 */

const float actuator_torque_mix_matrix[PWM_OUTPUT_CHANNEL_NUM][3] = 
{
    { -0.707107,  0.707107,  1.000000},
    {  0.707107, -0.707107,  1.000000},
    {  0.707107,  0.707107, -1.000000},
    { -0.707107, -0.707107, -1.000000},
    {  0.000000,  0.000000,  0.000000},
    {  0.000000,  0.000000,  0.000000},
};

const float actuator_force_mix_matrix[PWM_OUTPUT_CHANNEL_NUM][3] = 
{
    {  0.000000,  0.000000,  1.000000},
    {  0.000000,  0.000000,  1.000000},
    {  0.000000,  0.000000,  1.000000},
    {  0.000000,  0.000000,  1.000000},
    {  0.000000,  0.000000,  0.000000},
    {  0.000000,  0.000000,  0.000000},
};


void actuator_thread(void *argv)
{
    int i,j;
    int pwm_fd = -1;
    struct pwm_data_s pwm;
    struct controller_setpoint_s setpoint;
    struct system_status_s     system;
    
    orb_id_t setpoint_id = orb_subscribe("setpoint"); 
    orb_id_t system_id   = orb_subscribe("system");
    
    pwm_fd = lt_dev_open("pwm",O_WRONLY);
    
    if(pwm_fd > 0){
        lsh_printf("actuator start\r\n");
    }else{
        lsh_printf("Can't open pwm device\r\n");
    }
    
    pwm.frequency = 400.f;
    pwm.valid_channels = 4;
    
    while(1){
        orb_copy(system_id,&system,sizeof(system),0);
        
        if(system.armed == true){
            if(orb_copy(setpoint_id,&setpoint,sizeof(setpoint),0) > 0){
                for(i = 0;i < PWM_OUTPUT_CHANNEL_NUM;i++){
                    pwm.duty_cycle[i] = 0;
                    for(j = 0;j < 3;j++){
                        pwm.duty_cycle[i] += setpoint.torque.data[j] * actuator_torque_mix_matrix[i][j] + \
                                              setpoint.force.data[j] * actuator_force_mix_matrix[i][j];
                    }
                    pwm.duty_cycle[i] = constrain_float(pwm.duty_cycle[i],0.0f,1.f);
                    pwm.duty_cycle[i] *= 0.4f;
                    pwm.duty_cycle[i] += 0.42f;
                }
                lt_dev_write(pwm_fd,&pwm,sizeof(pwm),0);
            }
        }else{
            for(i = 0;i < PWM_OUTPUT_CHANNEL_NUM;i++){
                pwm.duty_cycle[i] = 0.4f;
            }
            lt_dev_write(pwm_fd,&pwm,sizeof(pwm),0);
        }
        
        
        lt_msleep(1);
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
