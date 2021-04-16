#include "baro.h"
#include <stdlib.h>
#include <string.h>
#include "device.h"
#include "hal_typedef.h"
#include "litos.h"
#include "lsh.h"
#include "uorb.h"
#include <math.h>
#include "lpfilter.h"

float baro_pressure_to_altitude(float pres,float ref)
{
	return 44330 * (1 - powf(((float)pres / (float)ref),(1/5.255)));
}

void baro_thread(void *argv)
{
    int _baro_fd;
    struct lpfilter_s  baro_filter;
    struct baro_report_s report;
    struct baro_data_s  baro_data;
    float  pressure_ref;
    bool   pressure_ref_init;
    int    pressure_ref_counter;
    
    
    orb_topic_t baro_topic;
    
    _baro_fd = lt_dev_open((char *)"spl06",O_RDONLY);
    
    if(_baro_fd < 0){
        lsh_printf("spl06 can not found\r\n");
    }else{
        lsh_printf("spl06 found\r\n");
    }
    
    baro_topic = orb_advertise((char *)"baro",sizeof(struct baro_data_s));
    
    pressure_ref = 0.f;
    pressure_ref_counter = 0;
    pressure_ref_init = false;
    lpfilter_init(&baro_filter,32.f,5.f);
    
    while(1){
        if(lt_dev_read(_baro_fd,&report,sizeof(report),0) > 0){
            
            if(pressure_ref_init){
                baro_data.pressure = report.pressure;//lpfilter_update(&baro_filter, report.pressure);
                baro_data.alt = baro_pressure_to_altitude(baro_data.pressure,pressure_ref);
                baro_data.temperature = report.temperature;
                baro_data.timestamp = 0;
                orb_publish(baro_topic,&baro_data,sizeof(baro_data));
            }else{
                pressure_ref += report.pressure;
                pressure_ref_counter++;
                if(pressure_ref_counter > 100){
                    pressure_ref /= pressure_ref_counter;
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
    lt_thread_create(baro_thread,(char *)"baro",384,NULL,20);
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


    
    
