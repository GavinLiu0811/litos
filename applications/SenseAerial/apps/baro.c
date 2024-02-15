#include "baro.h"
#include <stdlib.h>
#include <string.h>
#include "device.h"
#include "device_types.h"
#include "litos.h"
#include "lsh.h"
#include "uorb.h"
#include <math.h>
#include "lpfilter.h"
#include "hrtimer.h"


struct baro_device_info{
    char *name;
};

float baro_pressure_to_altitude(float pres,float ref)
{
	return 44330 * (1 - powf(((float)pres / (float)ref),(1/5.255)));
}

void baro_thread(void *argv)
{
    int    _baro_fd;
    struct lpfilter_s  baro_vel_filter;
    struct baro_report_s report;
    struct baro_data_s  baro_data;
    float  pressure_ref;
    float  dt;
    bool   pressure_ref_init;
    int    pressure_ref_counter;
    int    i;
    
    orb_topic_t baro_topic;

    struct baro_device_info baro_info_list[] = {
        {"spl06"},
        {"bmp280"},
        {"dps280"},
    };
    
    for(i = 0; i < sizeof(baro_info_list) / sizeof(struct baro_device_info); i++){
        _baro_fd = lt_dev_open(baro_info_list[i].name,O_RDONLY);
        if(_baro_fd > -1){
            pilink_log_and_print("[BARO]barometer [%s] found\r\n",baro_info_list[i].name);
            break;
        }
    }

    if(_baro_fd < 0){
        pilink_log_and_print("[BARO]can't found any barometer \r\n");
    }
    
    baro_topic = orb_advertise((char *)"baro",sizeof(struct baro_data_s));
    
    pressure_ref = 0.f;
    pressure_ref_counter = 0;
    pressure_ref_init = false;
    lpfilter_init(&baro_vel_filter,32.f,5.f);


    /* throw some dirty data away at the beginning */
    for(i = 0; i < 50; i++){
        lt_dev_read(_baro_fd,&report,sizeof(report),0); 
        lt_msleep(10);
    }
    
    while(1){
        if(lt_dev_read(_baro_fd,&report,sizeof(report),0) > 0){   
            if(pressure_ref_init){
                baro_data.pressure = report.pressure;

                baro_data.alt = baro_pressure_to_altitude(baro_data.pressure,pressure_ref);
                baro_data.temperature = report.temperature;

                uint64_t now = hrtimer_get_us();
                float dt = 1e-6f * (float)(now - baro_data.timestamp);

                if(dt > 0.005f && dt < 0.1f){
                    baro_data.vel = (baro_data.alt - baro_data.alt_last) / dt;  
                }else{   /*  wrong dt range */
                    baro_data.vel = 0;
                }

                baro_data.vel = lpfilter_update(&baro_vel_filter, baro_data.vel);
                baro_data.alt_last = baro_data.alt;
                baro_data.timestamp = now;
                
                orb_publish(baro_topic,&baro_data,sizeof(baro_data));
            }else{
                pressure_ref += report.pressure;
                pressure_ref_counter++;
                if(pressure_ref_counter > 100){
                    pressure_ref /= pressure_ref_counter;
                    baro_data.alt_last = baro_pressure_to_altitude(report.pressure,pressure_ref);
                    baro_data.timestamp = hrtimer_get_us();
                    pressure_ref_init = true;
                    pilink_log_and_print("[BARO] pressure reference is %.1f pa\r\n",pressure_ref);
                }
            }
        }

        lt_msleep(10);
    }
}

void baro_start(void)
{
    lt_thread_create(baro_thread,(char *)"baro",512,NULL,20);
}

int baro_main(int argc,char *argv[])
{
    
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("starting baro\r\n");
        baro_start();
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}


    
    
