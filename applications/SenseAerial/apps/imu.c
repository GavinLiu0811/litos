#include <stdlib.h>
#include <string.h>
#include "device.h"
#include "device_types.h"
#include "litos.h"
#include "lsh.h"
#include "imu.h"
#include "uorb.h"
#include "hrtimer.h"
#include "rotation.h"
#include "lpfilter.h"
#include "board.h"
#include "system.h"
#include "pilink_pilot.h"

struct imu_device_s{
    char *name;
    enum Rotation rotation;
};

void imu_thread(void *argv)
{
    int i;
    int _imu_fd = -1;
	
	orb_id_t sys_status_id;
	orb_id_t ex_imu_id;

	struct system_status_s imu_sys_status;

    struct imu_report_s imu_report;
    struct imu_data_s   imu_data;
	
    enum Rotation imu_rotation;
    
    struct lpfilter_s acc_filter[3];
    struct lpfilter_s gyro_filter[3];
    
    struct imu_device_s imu_list[] = {
        {"icm40607", IMU1_ROTATION},
        {"icm40609d",IMU2_ROTATION},
        {"mpu6000",  IMU3_ROTATION},
        {"mpu9250",  IMU4_ROTATION},
    };
    
    orb_topic_t imu_topic;
    
    imu_topic = orb_advertise((char *)"imu",sizeof(struct imu_data_s));
    
    for(i = 0; i < sizeof(imu_list) / sizeof(struct imu_device_s); i++){
        _imu_fd = lt_dev_open(imu_list[i].name,O_RDONLY);
        if(_imu_fd > -1){
            pilink_log_and_print("imu device [%s] found\r\n",imu_list[i].name);
            imu_rotation = imu_list[i].rotation;
            break;
        }
    }
    
    if(_imu_fd < 0){
        pilink_log_and_print("[IMU]Can't found any imu device\r\n");
    }
    
    for(i = 0; i < 3;i++){
        lpfilter_init(&acc_filter[i],500.f,20.f);
        lpfilter_init(&gyro_filter[i],500.f,50.f);
    }


	imu_sys_status.working_mode = STSTEM_WORKING_MODE_NORMAL;

	sys_status_id = orb_subscribe("system");
    ex_imu_id     = orb_subscribe("EX_IMU");

    while(1){
		orb_copy(sys_status_id, &imu_sys_status, sizeof(imu_sys_status), 0);

		if(imu_sys_status.working_mode != STSTEM_WORKING_MODE_HITL){
			if(_imu_fd > -1){
				if(lt_dev_read(_imu_fd,&imu_report,sizeof(imu_report),0) > 0){
					for(i = 0;i < 3;i++){
						imu_data.acc.data[i]  = lpfilter_update(&acc_filter[i],imu_report.acc.data[i]);
						imu_data.gyro.data[i] = lpfilter_update(&gyro_filter[i],imu_report.gyro.data[i]);
					}
					
					rotate3(imu_data.acc.data,imu_rotation);
					rotate3(imu_data.gyro.data,imu_rotation);
					
					imu_data.temperature = imu_report.acc.temperature;
					imu_data.timestamp   = hrtimer_get_us();
					orb_publish(imu_topic,&imu_data,sizeof(imu_data));
				}
			}else{
				lt_sleep(5);
				pilink_log_and_print("refind imu\r\n");
				for(i = 0; i < sizeof(imu_list) / sizeof(struct imu_device_s); i++){
					_imu_fd = lt_dev_open(imu_list[i].name,O_RDONLY);
					if(_imu_fd > -1){
						pilink_log_and_print("imu device [%s] found\r\n",imu_list[i].name);
						break;
					}
					lt_msleep(10);
				} 
			}
		}else{
			/* publish imu data from pilink module */

			struct pilink_pilot_imu_s ex_imu;

			if(orb_copy(ex_imu_id, &ex_imu, sizeof(ex_imu), 0) > 0){
				for(int k = 0; k < 3; k++){
					imu_data.acc.data[k]  = ex_imu.acc[k];
					imu_data.gyro.data[k] = ex_imu.gyro[k];
				}
			}

			imu_data.timestamp   = hrtimer_get_us();
			orb_publish(imu_topic,&imu_data,sizeof(imu_data));
		}

		lt_msleep(2);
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


    
    
