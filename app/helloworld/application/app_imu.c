#include "litos.h"
#include "app_imu.h"
#include "mpu9250.h"
#include "lsh.h"
#include "uorb.h"

void app_imu_thread()
{

}

void app_imu_thread_main(void *param)
{
    unsigned char imu_should_exit = 1; 
	int mpu9250_fd = -1;
    mpu9250_report rept;
    struct imu_data_s imu;
    orb_topic_t  imu_topic;
	int i;
    
	mpu9250_fd = lt_dev_open("mpu9250",O_RDONLY);
	
    if(mpu9250_fd < 0){
        imu_should_exit = 1;
    }else{
        imu_should_exit = 0;
		lsh_printf("app [imu] start...\r\n");
    }
    
    imu_topic = orb_advertise("imu",sizeof(struct imu_data_s));
    if(imu_topic == NULL){
        lsh_printf("advertise imu failed\n");
        imu_should_exit = 1;
    }
	
	while(!imu_should_exit){
		lt_msleep(1000);
		lt_dev_read(mpu9250_fd,&rept,sizeof(rept),0);
        for(i = 0;i < 3;i++){
            imu.acc[i]  = (float)rept.acc[i]  * 0.00237f;
            imu.gyro[i] = (float)rept.gyro[i] * 0.00237f;
            imu.mag[i]  = (float)rept.mag[i]  * 0.00237f;
        }
        orb_publish(imu_topic,&imu,sizeof(imu));
        lsh_printf("imu:published\r\n");
	}
    
    lt_dev_close(mpu9250_fd);
}
