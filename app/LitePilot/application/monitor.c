#include "monitor.h"
#include "imu.h"
#include "uorb.h"
#include "string.h"
#include "lsh.h"
#include "att_est.h"
#include "hrtimer.h"
#include "manual.h"
#include "baro.h"
#include "mag.h"

struct imu_data_s   mnt_imu;
struct attitude_s   mnt_att;
struct baro_data_s  mnt_baro;
struct mag_data_s   mnt_mag;
struct manual_cmd_s mnt_manual;

void monitor_thread(void *argv)
{
    orb_id_t imu_id;
    orb_id_t att_id;
    orb_id_t baro_id;
    orb_id_t mag_id;
    orb_id_t manual_id;
    
    imu_id = orb_subscribe("imu");
    att_id = orb_subscribe("att");
    mag_id = orb_subscribe("mag");
    baro_id = orb_subscribe("baro");
    manual_id = orb_subscribe("manual");
    
    while(1){
        orb_copy(imu_id,&mnt_imu,sizeof(mnt_imu),0);
        orb_copy(att_id,&mnt_att,sizeof(mnt_att),0);
        orb_copy(mag_id,&mnt_mag,sizeof(mnt_mag),0);
        orb_copy(baro_id,&mnt_baro,sizeof(mnt_baro),0);
        orb_copy(manual_id,&mnt_manual,sizeof(mnt_manual),0);
        
        lt_msleep(100);
    }
}

void monitor_start(void)
{
    lt_thread_create(monitor_thread,(char *)"monitor",256,NULL,10);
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
                
                for(i = 0;i < 300;i++){
                    lsh_printf("acc:%10.3f,%10.3f,%10.3f gyro:%10.6f,%10.6f,%10.6f\r\n",\
                            mnt_imu.acc.data[0],mnt_imu.acc.data[1],mnt_imu.acc.data[2],\
                            mnt_imu.gyro.data[0],mnt_imu.gyro.data[1],mnt_imu.gyro.data[2]);
                    lt_msleep(100);
                }
                
                lsh_printf("timestamp:%llu   tempareture:%6.2fC\r\n",mnt_imu.timestamp,mnt_imu.temperature);
            }
            
            if(strcmp(argv[2],"att") == 0){
                for(i = 0;i < 300;i++){    
                    lsh_printf("att:%10.3f,%10.3f,%10.3f\r\n",mnt_att.eulur.roll * 57.3f,mnt_att.eulur.pitch * 57.3f,mnt_att.eulur.yaw * 57.3f);
                    lt_msleep(100);
                }
            }
            
            if(strcmp(argv[2],"mag") == 0){
                
                for(i = 0;i < 300;i++){
                    lsh_printf("mag:%10.3f,%10.3f,%10.3f\r\n",mnt_mag.caled.data[0],mnt_mag.caled.data[1],mnt_mag.caled.data[2]);
                    lt_msleep(100);
                }
            }
            
            
            if(strcmp(argv[2],"baro") == 0){
                
                for(i = 0;i < 300;i++){
                    lsh_printf("baro: pressure:%10.3f,   alt: %10.3f, temperature:%5.1f\r\n",mnt_baro.pressure,0.f,mnt_baro.temperature);
                    lt_msleep(100);
                }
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
