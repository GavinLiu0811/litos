#include "litos.h"
#include "app_imu.h"
#include "uorb.h"
#include "lsh.h"

void app_att_est_thread_main(void *param)
{
    orb_id_t imu_id;
    struct imu_data_s imu;
	
    int flash_fd = -1;
    
	lt_msleep(500);
    
    imu_id = orb_subscribe("imu");

    if(imu_id == NULL){
        lsh_printf("subscribe imu failed\n");
    }

	flash_fd = lt_dev_open("w25qxx-0",DEVICE_FLAG_RDWR);
	if(flash_fd == NULL){
        lsh_printf("open w25qxx failed\n");
    }
    
    while(1){
        if(imu_id != NULL){
            if(orb_copy(imu_id,&imu,sizeof(imu),100000) > 0){
                lsh_printf("att:%5.2f %5.2f %5.2f \r\n",imu.acc[0],imu.acc[1],imu.acc[2]);
            }
        }
        lt_msleep(10);
    }

}
