#include <stdlib.h>
#include <string.h>
#include "device.h"
#include "hal_typedef.h"
#include "litos.h"
#include "lsh.h"
#include "app_imu.h"
#include "uorb.h"

void app_imu_thread(void *argv)
{
    int i;
    int _imu_fd;
    struct imu_report_s imu_report;
    struct imu_data_s   imu_data;
    
    orb_topic_t imu_topic;
    
    _imu_fd = lt_dev_open((char *)"imu0",O_RDONLY);
    
    if(_imu_fd < 0){
        lsh_printf("imu0 can not found\r\n");
    }else{
        lsh_printf("imu0 found\r\n");
    }
    
    imu_topic = orb_advertise((char *)"imu",sizeof(struct imu_data_s));
    
    while(1){
        if(lt_dev_read(_imu_fd,&imu_report,sizeof(imu_report),0) > 0){
            for(i = 0;i < 3;i++){
                imu_data.acc[i]  = imu_report.acc.data[i];
                imu_data.gyro[i] = imu_report.gyro.data[i];
            }
            imu_data.temperature = imu_report.acc.temperature;
            orb_publish(imu_topic,&imu_data,sizeof(imu_data));
        }
        
        lt_msleep(2);
    }
}

void imu_start(void)
{
    lt_thread_create(app_imu_thread,(char *)"IMU",256,NULL,20);
}

int app_imu_main(int argc,char *argv[])
{
    
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("starting imu\r\n");
        imu_start();
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}


    
    
