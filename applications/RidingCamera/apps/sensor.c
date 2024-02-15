#include "litos.h"
#include "lsh_cmd.h"
#include "string.h"
#include "device_types.h"
#include "uorb.h"
#include "board.h"
#include "kserver.h"
#include "stimer.h"
#include "param.h"


bool  run_sensor = true;
tid_t sensor_tid;

volatile float current_brightness[4];
volatile float current_temperature;

void sensor_thread(void *argv)
{
    int temp_device = -1;
    int bright_device = -1;

    temp_device = lt_dev_open("lm75bd",O_RDONLY);
    if(temp_device > -1){
        lsh_printf("temperature sensor opened\r\n");
    }else{
        lsh_printf("Can not open temperature sensor\r\n");
    }

    bright_device = lt_dev_open("veml6040",O_RDONLY);
    if(bright_device > -1){
        lsh_printf("brightness sensor opened\r\n");
    }else{
        lsh_printf("Can not open brightness sensor\r\n");
    }

    orb_topic_t temp_sensor_topic        = orb_advertise("temperature", sizeof(struct temperature_report_s));
    orb_topic_t brightness_sensor_topic  = orb_advertise("brightness",  sizeof(struct brightness_report_s));

    while(run_sensor){
        struct temperature_report_s t_report;
        if(lt_dev_read(temp_device, &t_report, sizeof(struct temperature_report_s), 0) > 0){
            current_temperature = t_report.temperature;

            orb_publish(temp_sensor_topic, &t_report, sizeof(t_report));
        }

        lt_msleep(500);

        struct brightness_report_s b_report;

        if(lt_dev_read(bright_device, &b_report, sizeof(struct brightness_report_s), 0) > 0){
            for(int i = 0; i < 4; i++){
                if(b_report.b[i] > 60000){
                    b_report.b[i] = current_brightness[i];
                }
                current_brightness[i] = b_report.b[i];
            }

            orb_publish(brightness_sensor_topic, &b_report, sizeof(b_report));   
        }

        lt_msleep(500);
    }

    lt_dev_close(temp_device);
    lt_thread_delete(sensor_tid);
}

void sensor_start(void)
{
    sensor_tid = lt_thread_create(sensor_thread,(char *)"sensor",1024,NULL,16);
}

int sensor_main(int argc,char *argv[])
{ 
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("start photo taking\r\n");
        run_sensor = true;
        sensor_start();
        return 0;
    }

    if(strcmp(argv[1],(char *)"stop") == 0){
        lsh_printf("stop photo taking\r\n");
        run_sensor = false;
        return 0;
    }

    if(strcmp(argv[1],(char *)"show") == 0){
        lsh_printf("Rbrightness is : %f\r\n", current_brightness[0]);
        lsh_printf("Gbrightness is : %f\r\n", current_brightness[1]);
        lsh_printf("Bbrightness is : %f\r\n", current_brightness[2]);
        lsh_printf("Wbrightness is : %f\r\n", current_brightness[3]);

        lsh_printf("temperature is: %f\r\n", current_temperature);

        return 0;
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}
