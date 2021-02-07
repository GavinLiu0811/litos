#include "monitor.h"
#include "imu.h"
#include "uorb.h"
#include "string.h"
#include "lsh.h"
#include "att_est.h"
#include "hrtimer.h"
#include "manual.h"

struct imu_data_s mnt_imu;
struct attitude_s mnt_att;
struct manual_cmd_s mnt_manual;

void monitor_thread(void *argv)
{
    orb_id_t imu_id;
    orb_id_t att_id;
    orb_id_t manual_id;
    
    imu_id = orb_subscribe("imu");
    att_id = orb_subscribe("att");
    manual_id = orb_subscribe("manual");
    
    while(1){
        if(orb_copy(imu_id,&mnt_imu,sizeof(mnt_imu),0) > 0){
            //lsh_printf("imu update\r\n"); 
        }
        
        if(orb_copy(att_id,&mnt_att,sizeof(mnt_att),0) > 0){
            //lsh_printf("att update\r\n"); 
        }
        
        if(orb_copy(manual_id,&mnt_manual,sizeof(mnt_manual),0) > 0){
            //lsh_printf("manual update\r\n"); 
        }
        
        lt_msleep(100);
    }
}

void monitor_start(void)
{
    lt_thread_create(monitor_thread,(char *)"monitor",512,NULL,10);
}

int monitor_main(int argc,char *argv[])
{
    int i;
    if(argc == 2){
        if(strcmp(argv[1],(char *)"start") == 0){
            lsh_printf("start monitor\r\n");
            monitor_start();
        }
    }
    
    if(argc == 3){
        if(strcmp(argv[1],"show") == 0){
            if(strcmp(argv[2],"imu") == 0){
                lsh_printf("acc:%10.3f,%10.3f,%10.3f\r\n",mnt_imu.acc.x,mnt_imu.acc.y,mnt_imu.acc.z);
                lsh_printf("timestamp:%llu   tempareture:%6.2fC\r\n",mnt_imu.timestamp,mnt_imu.temperature);
            }
            
            if(strcmp(argv[2],"att") == 0){
                lsh_printf("att:%10.3f,%10.3f,%10.3f\r\n",mnt_att.eulur.roll,mnt_att.eulur.pitch,mnt_att.eulur.yaw);
            }
            
            if(strcmp(argv[2],"time") == 0){
                lsh_printf("time from boot: %llu s\r\n",hrtimer_get_us() / 1000000);
            }
            
            if(strcmp(argv[2],"manual") == 0){
                if(mnt_manual.valid_channles > 16){
                    mnt_manual.valid_channles = 16;
                }
                lsh_printf("manual:  valid channel num is  %d \r\n",mnt_manual.valid_channles);
                for(i = 0;i < mnt_manual.valid_channles;i++){
                    lsh_printf("    channel %d is %6.3f\r\n",i,mnt_manual.channel[i]);
                }
                
                lsh_printf("\r\n    timestamp is %llu\r\n",mnt_manual.timestamp);
            }
        }
    }
    return 0;
}
