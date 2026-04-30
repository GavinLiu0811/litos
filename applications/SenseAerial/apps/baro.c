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

static float baro_pressure_to_altitude_impl(float pres,float ref)
{
	return 44330.0f * (1.0f - powf(pres / ref,(1.0f/5.255f)));
}

static void baro_thread(void *argv)
{
    (void)argv;
    int    _baro_fd = -1;
    struct lpfilter_s  baro_vel_filter;
    struct baro_report_s report;
    struct baro_data_s  baro_data;
    float  pressure_ref;
    bool   pressure_ref_init;
    int    pressure_ref_counter;
    int    i;
    
    orb_topic_t baro_topic;

    struct baro_device_info baro_info_list[] = {
        {"/dev/spl06"},
        {"/dev/bmp280"},
        {"/dev/dps280"},
    };
    
    for(i = 0; (size_t)i < sizeof(baro_info_list) / sizeof(struct baro_device_info); i++){
        _baro_fd = vfs_open(baro_info_list[i].name,O_RDONLY);
        if(_baro_fd > -1){
            lsh_printf("[BARO]barometer [%s] found\r\n",baro_info_list[i].name);
            break;
        }
    }

    if(_baro_fd < 0){
        lsh_printf("[BARO]can't found any barometer \r\n");
    }
    
    char baro_topic_name[] = "baro";  // cppcheck-suppress misra-c2012-7.4
    baro_topic = orb_advertise(baro_topic_name,sizeof(struct baro_data_s));
    
    pressure_ref = 0.f;
    pressure_ref_counter = 0;
    pressure_ref_init = false;
    lpfilter_init(&baro_vel_filter,32.f,5.f);


    /* throw some dirty data away at the beginning */
    for(i = 0; i < 50; i++){
        (void)vfs_read(_baro_fd,&report,sizeof(report));
        lt_msleep(10);
    }
    
    while(1){
        if(vfs_read(_baro_fd,&report,sizeof(report)) > 0){   
            if(pressure_ref_init){
                baro_data.pressure = report.pressure;

                baro_data.alt = baro_pressure_to_altitude_impl(baro_data.pressure,pressure_ref);
                baro_data.temperature = report.temperature;

                uint64_t now = hrtimer_get_us();
                float dt = 1e-6f * (float)(now - baro_data.timestamp);  // cppcheck-suppress misra-c2012-10.8

                if((dt > 0.005f) && (dt < 0.1f)){
                    baro_data.vel = (baro_data.alt - baro_data.alt_last) / dt;  
                }else{   /*  wrong dt range */
                    baro_data.vel = 0;
                }

                baro_data.vel = lpfilter_update(&baro_vel_filter, baro_data.vel);
                baro_data.alt_last = baro_data.alt;
                baro_data.timestamp = now;
                
                (void)orb_publish(baro_topic,&baro_data,sizeof(baro_data));
            }else{
                pressure_ref += report.pressure;
                pressure_ref_counter++;
                if(pressure_ref_counter > 100){
                    pressure_ref /= (float)pressure_ref_counter;
                    baro_data.alt_last = baro_pressure_to_altitude_impl(report.pressure,pressure_ref);
                    baro_data.timestamp = hrtimer_get_us();
                    pressure_ref_init = true;
                    lsh_printf("[BARO] pressure reference is %.1f pa\r\n",pressure_ref);
                }
            }
        }

        lt_msleep(10);
    }
}

void baro_start(void)
{
    char baro_name[] = "baro";   // cppcheck-suppress misra-c2012-7.4
    (void)lt_thread_create(baro_thread,baro_name,512,NULL,20);
}

int baro_main(int argc,char *argv[])  // cppcheck-suppress misra-c2012-8.7
{
    (void)argc;
    char start_arg[] = "start";  // cppcheck-suppress misra-c2012-7.4
    
    if(strcmp(argv[1],start_arg) == 0){
        lsh_printf("starting baro\r\n");
        baro_start();
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}


    
    
