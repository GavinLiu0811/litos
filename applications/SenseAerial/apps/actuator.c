#include "actuator.h"
#include "litos.h"
#include "lsh.h"
#include "string.h"
#include "controller.h"
#include "uorb.h"
#include "mathlib.h"
#include "system.h"
#include <errno.h>
#include <stdlib.h>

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

/*   
 *   3      1
 *    \    /
 *     \  /
 *     /  \
 *    /    \
 *   2      0
 */

/*const float actuator_torque_mix_matrix[PWM_OUTPUT_CHANNEL_NUM][3] = 
{
    { -0.707107, -0.707107, -1.000000},
    { -0.707107,  0.707107,  1.000000},
    {  0.707107, -0.707107,  1.000000},
    {  0.707107,  0.707107, -1.000000},
    {  0.000000,  0.000000,  0.000000},
    {  0.000000,  0.000000,  0.000000},
};*/


/*   
 *   0      2
 *    \    /
 *     \  /
 *     /  \
 *    /    \
 *   3      1
 */

/*
const float actuator_torque_mix_matrix[PWM_OUTPUT_CHANNEL_NUM][3] = 
{
    {  0.707107,  0.707107, -1.000000},
    { -0.707107, -0.707107, -1.000000},
    { -0.707107,  0.707107,  1.000000},
    {  0.707107, -0.707107,  1.000000},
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
*/


enum actuator_working_mode_e{
    ACTUATOR_WORKING_MODE_NORMAL = 0,
    ACTUATOR_WORKING_MODE_TEST,
    ACTUATOR_WORKING_MODE_STANDBY,
	ACTUATOR_WORKING_MODE_DISABLE,
};

static enum actuator_working_mode_e actuator_working_mode;
static struct actuator_output_s actuator_test_value;

void actuator_thread(void *argv)
{
    (void)argv;
    int i;
    int j;
    int pwm_fd = -1;
    int standby_counter = 0;
    struct actuator_output_s     output;
    struct controller_setpoint_s setpoint;
    struct system_status_s       system;

    actuator_working_mode = ACTUATOR_WORKING_MODE_NORMAL;
    
    char setpoint_name[] = "setpoint";  // cppcheck-suppress misra-c2012-7.4
    orb_id_t setpoint_id = orb_subscribe(setpoint_name);
    char system_name[] = "system";  // cppcheck-suppress misra-c2012-7.4
    orb_id_t system_id   = orb_subscribe(system_name);

    char actuator_name[] = "actuator";  // cppcheck-suppress misra-c2012-7.4
    orb_topic_t actuator_topic = orb_advertise(actuator_name, sizeof(struct actuator_output_s));
    
    pwm_fd = vfs_open("/dev/pwm",O_WRONLY);
    
    if(pwm_fd > 0){
        lsh_printf("actuator start\r\n");
    }else{
        lsh_printf("Can't open pwm device\r\n");
    }
    
    output.pwm.frequency = 400.f;
    output.pwm.valid_channels = 4;
    
    while(1){
        if(actuator_working_mode == ACTUATOR_WORKING_MODE_TEST){
            output = actuator_test_value;
            lt_msleep(50);
        }
        
        if(actuator_working_mode == ACTUATOR_WORKING_MODE_STANDBY){
            standby_counter++;
            
            if(standby_counter <= 2000){
                for(i = 0;i < 4;i++){
                    output.pwm.duty_cycle[i] = 0.4f;
                }
            }

            if((standby_counter > 2000) && (standby_counter <= 2050)){
                for(i = 0;i < 4;i++){
                    output.pwm.duty_cycle[i] = 0.42f;
                }
            }

            if(standby_counter > 2200){
                standby_counter = 0;
            }

            lt_msleep(50);
        }

        if(actuator_working_mode == ACTUATOR_WORKING_MODE_NORMAL){
            (void)orb_copy(system_id,&system,sizeof(system),0);
            
            if(system.armed == true){
                if(orb_copy(setpoint_id,&setpoint,sizeof(setpoint),0) > 0){
                    for(i = 0;i < PWM_OUTPUT_CHANNEL_NUM;i++){
                        output.pwm.duty_cycle[i] = 0;
                        for(j = 0;j < 3;j++){
                            output.pwm.duty_cycle[i] = output.pwm.duty_cycle[i] + (setpoint.torque.data[j] * actuator_torque_mix_matrix[i][j]) + (setpoint.force.data[j] * actuator_force_mix_matrix[i][j]);
                        }
                        output.pwm.duty_cycle[i] = constrain_float(output.pwm.duty_cycle[i],0.0f,1.f);
                        output.pwm.duty_cycle[i] *= 0.4f;
                        output.pwm.duty_cycle[i] += 0.42f;
                    }
                }
            }else{
                for(i = 0;i < PWM_OUTPUT_CHANNEL_NUM;i++){
                    output.pwm.duty_cycle[i] = 0.4f;
                }
            }
            lt_msleep(1);
        }

		if(actuator_working_mode == ACTUATOR_WORKING_MODE_DISABLE){
            for(i = 0;i < 4;i++){
				output.pwm.duty_cycle[i] = 0.4f;
			}
            lt_msleep(50);
        }

		
		(void)orb_publish(actuator_topic, &output, sizeof(output));
		(void)vfs_write(pwm_fd, &(output.pwm),sizeof(struct pwm_data_s));
    }
}


void actuator_start(void)
{
    char actuator_thread_name[] = "actuator";  // cppcheck-suppress misra-c2012-7.4
    (void)lt_thread_create(actuator_thread,actuator_thread_name,512,NULL,20);
}

int actuator_main(int argc,char *argv[])  // cppcheck-suppress misra-c2012-8.7
{
    bool cmd_handled = false;
    int i;
    int channel;
    float value;

    char start_cmd[] = "start";  // cppcheck-suppress misra-c2012-7.4
    if(strcmp(argv[1],start_cmd) == 0){
        lsh_printf("starting actuator\r\n");
        actuator_start();
        cmd_handled = true;
    }

    if(argc == 3){
        char set_mode_arg[] = "set-mode";  // cppcheck-suppress misra-c2012-7.4
        if(strcmp(argv[1],set_mode_arg) == 0){
            char test_arg[] = "test";  // cppcheck-suppress misra-c2012-7.4
            if(strcmp(argv[2],test_arg) == 0){
                for(i = 0;i < PWM_OUTPUT_CHANNEL_NUM;i++){
                    actuator_test_value.pwm.duty_cycle[i] = 0.4f;
                }
                lsh_printf("[ACTUATOR] set mode to TEST mode\r\n");
                lsh_printf("[ACTUATOR] [WARNING] all motor is ARMED now!\r\n");
                actuator_working_mode = ACTUATOR_WORKING_MODE_TEST;
                cmd_handled = true;
            }

            char normal_arg[] = "normal";  // cppcheck-suppress misra-c2012-7.4
            if(strcmp(argv[2],normal_arg) == 0){
                for(i = 0;i < PWM_OUTPUT_CHANNEL_NUM;i++){
                    actuator_test_value.pwm.duty_cycle[i] = 0.4f;
                }

                lsh_printf("[ACTUATOR] set mode to NORMAL mode\r\n");
                actuator_working_mode = ACTUATOR_WORKING_MODE_NORMAL;
                cmd_handled = true;
            }

            char standby_arg[] = "standby";  // cppcheck-suppress misra-c2012-7.4
            if(strcmp(argv[2],standby_arg) == 0){

                lsh_printf("[ACTUATOR] set mode to STANDBY mode\r\n");
                actuator_working_mode = ACTUATOR_WORKING_MODE_STANDBY;
                cmd_handled = true;
            }

			char disable_arg[] = "disable";  // cppcheck-suppress misra-c2012-7.4
			if(strcmp(argv[2],disable_arg) == 0){

                lsh_printf("[ACTUATOR] set mode to DISABLE mode\r\n");
                actuator_working_mode = ACTUATOR_WORKING_MODE_DISABLE;
                cmd_handled = true;
            }
        }
    }

    if(argc == 4){
        char set_pwm_arg[] = "set-pwm";  // cppcheck-suppress misra-c2012-7.4
        if(strcmp(argv[1],set_pwm_arg) == 0){
            errno = 0;
            channel = (int)strtol(argv[2],NULL,10);  // cppcheck-suppress misra-c2012-22.8,misra-c2012-22.9
            errno = 0;
            value   = strtof(argv[3],NULL);  // cppcheck-suppress misra-c2012-21.7,misra-c2012-22.8,misra-c2012-22.9
            errno = 0;

            if(((channel > -1) && (channel < PWM_OUTPUT_CHANNEL_NUM)) && ((value >= 0.0f) && (value <= 1.0f))){
                actuator_test_value.pwm.duty_cycle[channel] = value;
                lsh_printf("[ACTUATOR] set value of pwm channel %d to %f \r\n",channel, value);
                cmd_handled = true;
            }
        }
    }

    if(!cmd_handled){  
        lsh_printf("\r\nwrong arg\r\n");
    }
    return 0;
}
