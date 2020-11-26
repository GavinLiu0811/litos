#include "baro.h"
#include <stdlib.h>
#include <string.h>
#include "device.h"
#include "hal_typedef.h"
#include "litos.h"
#include "lsh.h"
#include "uorb.h"

void baro_thread(void *argv)
{
    int _baro_fd;
    struct baro_report_s report;
    struct baro_data_s  baro_data;
    
    orb_topic_t baro_topic;
    
    _baro_fd = lt_dev_open((char *)"spl06",O_RDONLY);
    
    if(_baro_fd < 0){
        lsh_printf("spl06 can not found\r\n");
    }else{
        lsh_printf("spl06 found\r\n");
    }
    
    baro_topic = orb_advertise((char *)"baro",sizeof(struct baro_data_s));
    
    while(1){
        if(lt_dev_read(_baro_fd,&report,sizeof(report),0) > 0){
            baro_data.pressure = report.pressure;
            baro_data.temperature = report.temperature;
            baro_data.timestamp = 0;
            orb_publish(baro_topic,&baro_data,sizeof(baro_data));
        }
        
        lt_msleep(5);
    }
}

void baro_start(void)
{
    lt_thread_create(baro_thread,(char *)"baro",1024,NULL,20);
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


    
    
