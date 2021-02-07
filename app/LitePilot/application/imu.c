#include <stdlib.h>
#include <string.h>
#include "device.h"
#include "hal_typedef.h"
#include "litos.h"
#include "lsh.h"
#include "imu.h"
#include "uorb.h"
#include "hrtimer.h"
#include "rotation.h"
#include "lpfilter.h"

struct imu_device_s{
    char *name;
    enum Rotation rotation;
};



void imu_thread(void *argv)
{
    int i;
    int _imu_fd = -1;
    struct imu_report_s imu_report;
    struct imu_data_s   imu_data;
    float  acc[3];
    float  gyro[3];
    enum Rotation imu_rotation;
    
    struct lpfilter_s acc_filter[3];
    struct lpfilter_s gyro_filter[3];
    
    struct imu_device_s imu_list[] = {
        {"icm40607",ROTATION_NONE},
        {"mpu6000",ROTATION_NONE},
        {"mpu9250",ROTATION_NONE},
        {"icm40609d",ROTATION_ROLL_180_YAW_90},
        {"icm40609d2",ROTATION_ROLL_180_YAW_90},
    };
    
    
    orb_topic_t imu_topic;
    
    imu_topic = orb_advertise((char *)"imu",sizeof(struct imu_data_s));
    
    for(i = 0; i < sizeof(imu_list) / sizeof(struct imu_device_s); i++){
        _imu_fd = lt_dev_open(imu_list[i].name,O_RDONLY);
        if(_imu_fd > -1){
            lsh_printf("imu device [%s] found\r\n",imu_list[i].name);
            imu_rotation = imu_list[i].rotation;
            break;
        }
    }
    
    if(_imu_fd < 0){
        lsh_printf("[IMU]Can't found any imu device\r\n");
    }
    
    for(i = 0; i < 3;i++){
        lpfilter_init(&acc_filter[i],500.f,20.f);
        lpfilter_init(&gyro_filter[i],500.f,20.f);
    }
    
    while(1){
        if(_imu_fd > -1){
            if(lt_dev_read(_imu_fd,&imu_report,sizeof(imu_report),0) > 0){
                for(i = 0;i < 3;i++){
                    acc[i]  = lpfilter_update(&acc_filter[i],imu_report.acc.data[i]);
                    gyro[i] = lpfilter_update(&gyro_filter[i],imu_report.gyro.data[i]);
                }
                
                rotate3(acc,imu_rotation);
                rotate3(gyro,imu_rotation);
                
                imu_data.acc.x = acc[0];
                imu_data.acc.y = acc[1];
                imu_data.acc.z = acc[2];
                
                imu_data.gyro.x = gyro[0];
                imu_data.gyro.y = gyro[1];
                imu_data.gyro.z = gyro[2];
                imu_data.temperature = imu_report.acc.temperature;
                imu_data.timestamp   = hrtimer_get_us();
                orb_publish(imu_topic,&imu_data,sizeof(imu_data));
            }
            
            lt_msleep(2);
        }else{
            lt_sleep(5);
            lsh_printf("refind imu\r\n");
            for(i = 0; i < sizeof(imu_list) / sizeof(struct imu_device_s); i++){
                _imu_fd = lt_dev_open(imu_list[i].name,O_RDONLY);
                if(_imu_fd > -1){
                    lsh_printf("imu device [%s] found\r\n",imu_list[i].name);
                    break;
                }
                lt_msleep(10);
            } 
        }
    }
}

void imu_start(void)
{
    lt_thread_create(imu_thread,(char *)"IMU",1024,NULL,30);
}

int imu_main(int argc,char *argv[])
{
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("starting imu\r\n");
        imu_start();
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}


    
    
