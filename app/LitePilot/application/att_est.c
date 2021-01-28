#include "litos.h"
#include "lsh.h"
#include "uorb.h"
#include "imu.h"
#include "ahrs.h"
#include "mag.h"
#include "att_est.h"
#include <string.h>
#include "hrtimer.h"

void att_est_thread(void *argv)
{
    float dtimer = 0.f;
    int   dcounter = 0;
    
    struct ahrs_estimator_s estimator;
    struct imu_data_s   imu;
    struct mag_data_s   mag;
    struct attitude_s   att;
    
    uint64_t  now,timestamp_last;
    float dt;
    
    int i;
    
    orb_id_t    imu_orb_id;
    orb_topic_t att_topic;
    
    att_topic = orb_advertise("att",sizeof(att));

    imu_orb_id = orb_subscribe("imu");
    
    memset(&imu,0x00,sizeof(imu));
    imu.acc[2] = -9.8f;
    
    ahrs_init(&estimator,imu.acc,imu.gyro,mag.data);
    
    
    
    while(1){
        if(orb_copy(imu_orb_id,&imu,sizeof(imu),5000) > 0){
            ahrs_apply_acc(&estimator,imu.acc);
            ahrs_apply_gyro(&estimator,imu.gyro);
            
            now = hrtimer_get_us();
            dt = 1e-6f * (float)(now - timestamp_last); 
            timestamp_last = now; 
            
            /* only run attitude estimating in 50Hz to 2000Hz  */
            if(dt > 0.0005f && dt < 0.02f){
                ahrs_update(&estimator,dt);
                dtimer+=dt;
            }
            
            att.roll  = estimator.eulur[0];
            att.pitch = estimator.eulur[1];
            att.yaw   = estimator.eulur[2];
            att.rollspeed  = estimator.gyro[0];
            att.pitchspeed = estimator.gyro[1];
            att.yawspeed   = estimator.gyro[2];
            
            
            for(i = 0;i < 4;i++){
                att.q[i] = estimator.q[i];
            }

            orb_publish(att_topic,&att,sizeof(att));
            
            lt_msleep(2);
        }else{
            lsh_printf("[ATT EST]imu data lost\r\n");
        }
    }
}

void att_est_start(void)
{
    lt_thread_create(att_est_thread,(char *)"ATT EST",1024,NULL,19);
}

int att_est_main(int argc,char *argv[])
{
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("starting att est\r\n");
        att_est_start();
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}

