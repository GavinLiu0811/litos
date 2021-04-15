#include "litos.h"
#include "lsh.h"
#include "uorb.h"
#include "imu.h"
#include "ahrs.h"
#include "mag.h"
#include "att_est.h"
#include <string.h>
#include "hrtimer.h"
#include "glahrs.h"

void att_est_thread(void *argv)
{
    struct glahrs_estimator_s att_estimator;
    
    struct imu_data_s   imu;
    struct mag_data_s   mag;
    struct attitude_s   att;
    
    uint64_t  now,timestamp_last;
    float dt;
    
    orb_id_t    imu_orb_id;
    orb_id_t    mag_orb_id;
    
    orb_topic_t att_topic;
    
    att_topic = orb_advertise("att",sizeof(att));
    imu_orb_id = orb_subscribe("imu");
    mag_orb_id = orb_subscribe("mag");

    imu.acc  = vector3f_init(0,0,-9.8f);
    mag.data = vector3f_init(350.f,0,0);
    
    glahrs_init(&att_estimator,imu.acc,mag.data);
    
    while(1){
        if(orb_copy(imu_orb_id,&imu,sizeof(imu),5000) > 0){
            now = hrtimer_get_us();
            dt = 1e-6f * (float)(now - timestamp_last); 
            timestamp_last = now; 
            
            glahrs_apply_acc(&att_estimator, imu.acc);
            glahrs_apply_gyro(&att_estimator,imu.gyro);
            
            
            if(orb_copy(mag_orb_id,&mag,sizeof(mag),0) > 0){
                glahrs_apply_mag(&att_estimator,mag.caled);
            }
            
            /* only run attitude estimating in 50Hz to 2000Hz  */
            if(dt > 0.0005f && dt < 0.02f){
                glahrs_update(&att_estimator,dt);
            }
            
            att.eulur  = att_estimator.eulur;
            att.rate   = att_estimator.gyro;
            att.q      = att_estimator.q;
            att.timestamp = now;

            orb_publish(att_topic,&att,sizeof(att));
            
        }else{
            lsh_printf("[ATT EST]imu data lost\r\n");
        }
    }
}

void att_est_start(void)
{
    lt_thread_create(att_est_thread,(char *)"ATT EST",256,NULL,19);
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

