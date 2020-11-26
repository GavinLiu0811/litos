#include "monitor.h"
#include "app_imu.h"
#include "baro.h"
#include "uorb.h"
#include "string.h"
#include "lsh.h"

struct imu_data_s imu;
struct baro_data_s baro;

void monitor_thread(void *argv)
{
    
    orb_id_t imu_id;
    orb_id_t baro_id;
    
    lt_msleep(100);
    imu_id = orb_subscribe("imu");
    baro_id = orb_subscribe("baro");
    
    while(1){
        orb_copy(imu_id,&imu,sizeof(imu),0);
        orb_copy(baro_id,&baro,sizeof(baro),0);
        
        lt_msleep(100);
    }
}

void monitor_start(void)
{
    lt_thread_create(monitor_thread,(char *)"monitor",512,NULL,10);
}

int monitor_main(int argc,char *argv[])
{
    if(argc == 2){
        if(strcmp(argv[1],(char *)"start") == 0){
            lsh_printf("start monitor\r\n");
            monitor_start();
        }
    }
    
    if(argc == 3){
        if(strcmp(argv[1],"show") == 0){
            if(strcmp(argv[2],"imu") == 0){
                lsh_printf("acc:%10.3f,%10.3f,%10.3f\r\n",imu.acc[0],imu.acc[1],imu.acc[2]);
            }
            
            if(strcmp(argv[2],"baro") == 0){
                lsh_printf("baro: pressure %12.3f, temp:%6.2f\r\n",baro.pressure,baro.temperature);
            }
        }
    }
    return 0;
}
