#include "mag.h"
#include <stdlib.h>
#include <string.h>
#include "device.h"
#include "hal_typedef.h"
#include "litos.h"
#include "lsh.h"
#include "uorb.h"

void mag_thread(void *argv)
{
    int _mag_fd;
    struct mag_report_s report;
    struct mag_data_s  mag_data;
    
    orb_topic_t mag_topic;
    
    _mag_fd = lt_dev_open((char *)"ist8310",O_RDONLY);
    
    if(_mag_fd < 0){
        lsh_printf("ist8310 can not found\r\n");
    }else{
        lsh_printf("ist8310 found\r\n");
    }
    
    mag_topic = orb_advertise((char *)"mag",sizeof(struct mag_data_s));
    
    while(1){
        if(lt_dev_read(_mag_fd,&report,sizeof(report),0) > 0){
            mag_data.data[0] = report.data[0];
            mag_data.data[1] = report.data[1];
            mag_data.data[2] = report.data[2];
            mag_data.temperature = report.temperature;
            mag_data.timestamp = 0;
            orb_publish(mag_topic,&mag_data,sizeof(mag_data));
        }
        
        lt_msleep(5);
    }
}

void mag_start(void)
{
    lt_thread_create(mag_thread,(char *)"mag",1024,NULL,20);
}

int mag_main(int argc,char *argv[])
{
    
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("starting mag\r\n");
        mag_start();
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}


    
    
