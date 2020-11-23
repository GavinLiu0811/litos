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
    int i,j;
    int _imu_fd;
    struct imu_fifo_report_s imu_fifo;
    struct imu_data_s  imu_data;
    
    orb_topic_t imu_topic;
    
    _imu_fd = lt_dev_open((char *)"imu0",O_RDONLY);
    
    if(_imu_fd < 0){
        lsh_printf("imu0 can not found\r\n");
    }else{
        lsh_printf("imu0 found\r\n");
    }
    
    imu_topic = orb_advertise((char *)"imu",sizeof(struct imu_data_s));
    
    while(1){
        lt_dev_read(_imu_fd,&imu_fifo,sizeof(imu_fifo),0);
        
        if(imu_fifo.samples > 0){
            imu_data.timestamp = 0x00;
            
            for(i = 0; i < 3; i++){
                imu_data.acc[i] = 0;
            }
            
            imu_data.temperature = 0;
            
            for(i = 0; i < imu_fifo.samples; i++){
                for(j = 0; j < 3; j++){
                    imu_data.acc[j]  += imu_fifo.reports[i].acc.data[j];
                    imu_data.gyro[j]  += imu_fifo.reports[i].gyro.data[j];
                }
                
                imu_data.temperature += imu_fifo.reports[i].acc.temperature;
           }
            
           for(j = 0; j < 3; j++){
               imu_data.acc[j]  /= imu_fifo.samples;
               imu_data.gyro[j] /= imu_fifo.samples;
           }
           
           imu_data.temperature /= imu_fifo.samples;
           orb_publish(imu_topic,&imu_data,sizeof(imu_data));
        }

        
//        lsh_printf("imu:%7.3f %7.3f %7.3f\r\n",
//            imu_data.acc[0],imu_data.acc[1],imu_data.acc[2]);
        lt_msleep(10);
    }
}

void imu_start(void)
{
    lt_thread_create(app_imu_thread,(char *)"IMU",1024,NULL,20);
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


    
    
