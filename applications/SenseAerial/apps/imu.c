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


static uint32_t imu_print_times = 0;

struct imu_device_s{
    char *name;
    enum Rotation rotation;
};

void imu_thread(void *argv)
{
    (void)argv;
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
        {"/dev/icm40607", IMU1_ROTATION},
        {"/dev/icm40609d",IMU2_ROTATION},
        {"/dev/mpu6000",  IMU3_ROTATION},
		{"/dev/icm42688", IMU4_ROTATION},
    };
    
    orb_topic_t imu_topic;

    imu_topic = orb_advertise((char *)"imu",sizeof(struct imu_data_s));  // cppcheck-suppress misra-c2012-11.8
    
    for(i = 0; i < sizeof(imu_list) / sizeof(struct imu_device_s); i++){  // cppcheck-suppress misra-c2012-10.4
        _imu_fd = vfs_open(imu_list[i].name,O_RDONLY);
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
        (void)lpfilter_init(&acc_filter[i],500.f,20.f);
        (void)lpfilter_init(&gyro_filter[i],500.f,50.f);
    }


	imu_sys_status.working_mode = STSTEM_WORKING_MODE_NORMAL;

    char sys_str[] = "system";       // cppcheck-suppress misra-c2012-7.4
    char ex_imu_str[] = "EX_IMU";    // cppcheck-suppress misra-c2012-7.4
    sys_status_id = orb_subscribe(sys_str);
    ex_imu_id     = orb_subscribe(ex_imu_str);

	uint32_t print_timer = 0;

    while(1){
		(void)orb_copy(sys_status_id, &imu_sys_status, sizeof(imu_sys_status), 0);

		if(imu_sys_status.working_mode != STSTEM_WORKING_MODE_HITL){
			if(_imu_fd > -1){
					if(vfs_read(_imu_fd,&imu_report,sizeof(imu_report)) > 0){
					for(i = 0;i < 3;i++){
						imu_data.acc.data[i]  = (float)lpfilter_update(&acc_filter[i],imu_report.acc.data[i]);  
						imu_data.gyro.data[i] = (float)lpfilter_update(&gyro_filter[i],imu_report.gyro.data[i]);  
					}
					
					rotate3(imu_data.acc.data,imu_rotation);
					rotate3(imu_data.gyro.data,imu_rotation);
					
					imu_data.temperature = imu_report.acc.temperature;
					imu_data.timestamp   = hrtimer_get_us();  
					(void)orb_publish(imu_topic,&imu_data,sizeof(imu_data));
				}else{
					lsh_printf("[IMU] failed to read IMU data\r\n");
					lt_msleep(1000);
				}

				if(imu_print_times > 0U){
					if(print_timer == 0U){
						imu_print_times--;
						print_timer = 50;
						lsh_printf("[IMU] acc: %5.1f %5.1f %5.1f\r\n", imu_data.acc.data[0], imu_data.acc.data[1], imu_data.acc.data[2]);
					}else{
						print_timer--;
					}
				}
				
			}else{
				lt_sleep(5);
				lsh_printf("refind imu\r\n");
				for(i = 0; i < sizeof(imu_list) / sizeof(struct imu_device_s); i++){  // cppcheck-suppress misra-c2012-10.4
					_imu_fd = vfs_open(imu_list[i].name,O_RDONLY);
					if(_imu_fd > -1){
						lsh_printf("imu device [%s] found\r\n",imu_list[i].name);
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
			(void)orb_publish(imu_topic,&imu_data,sizeof(imu_data));
		}

		lt_msleep(2);
    }
}

void imu_start(void)
{
    (void)lt_thread_create(imu_thread,(char *)"IMU",1024,NULL,30);  // cppcheck-suppress misra-c2012-11.8
}

// cppcheck-suppress misra-c2012-8.7
int imu_main(int argc,char *argv[])
{
    (void)argc;

    if(strcmp(argv[1],(char *)"start") == 0){  // cppcheck-suppress misra-c2012-11.8
        lsh_printf("starting imu\r\n");
        imu_start();
    }
    else if(strcmp(argv[1],(char *)"show") == 0){  // cppcheck-suppress misra-c2012-11.8
        imu_print_times = 1000;
    }
    else{
        lsh_printf("\r\nwrong arg\r\n");
    }
    return 0;
}


    
    
