#include "litos.h"
#include "lsh.h"
#include "uorb.h"
#include "imu.h"
#include "mag.h"
#include "attitude_estimator.h"
#include <string.h>
#include "hrtimer.h"
#include "glahrs.h"
#include "app_pilink.h"
#include "pilink_pilot.h"

extern bool att_est_exit;
extern uint32_t att_est_print_times;

bool att_est_exit = false;
uint32_t att_est_print_times = 0;

static void att_est_thread(void *argv)
{
    (void)argv;
    struct glahrs_estimator_s att_estimator;
    
    struct imu_data_s   imu;
    struct mag_data_s   mag;
    struct attitude_s   att;

    struct quaternion_s qvio;
    (void)qvio;

    struct pilink_pilot_vio_s vio_data;
    
    uint64_t  now;
    uint64_t timestamp_last;
    float dt;
    
    orb_id_t    imu_orb_id;
    orb_id_t    mag_orb_id;
    orb_id_t    vio_orb_id;
    
    orb_topic_t att_topic;
    
    char att_topic_name[] = "attitude";  // cppcheck-suppress misra-c2012-7.4
    att_topic = orb_advertise(att_topic_name,sizeof(att));
    char imu_name[] = "imu";  // cppcheck-suppress misra-c2012-7.4
    imu_orb_id = orb_subscribe(imu_name);
    char mag_name[] = "mag";  // cppcheck-suppress misra-c2012-7.4
    mag_orb_id = orb_subscribe(mag_name);
    char vio_name[] = "VIO";  // cppcheck-suppress misra-c2012-7.4
    vio_orb_id = orb_subscribe(vio_name);

    imu.acc  = vector3f_init(0,0,-9.8f);
    mag.raw  = vector3f_init(350.f,0,0);
    
    glahrs_init(&att_estimator,imu.acc,mag.raw);
    
    uint32_t print_timer = 0;
    
    while(!att_est_exit){
        if(orb_copy(imu_orb_id,&imu,sizeof(imu),5000) > 0){
            now = hrtimer_get_us();
            dt = 1e-6f * (float)(now - timestamp_last);  // cppcheck-suppress misra-c2012-10.8
            timestamp_last = now; 
            
            glahrs_apply_acc(&att_estimator, imu.acc);
            glahrs_apply_gyro(&att_estimator,imu.gyro);
                
			if(orb_copy(mag_orb_id,&mag,sizeof(mag),0) > 0){
				glahrs_apply_mag(&att_estimator,mag.caled);
			}

            if(orb_copy(vio_orb_id,&vio_data,sizeof(struct pilink_pilot_vio_s),0) > 0){
				qvio = Q_init(vio_data.q[0],vio_data.q[1],vio_data.q[2],vio_data.q[3]);

				struct vector3f_s mag_in_ned = {{350, 0, 0}};
				struct vector3f_s mag_in_frd = Q_rotate(mag_in_ned, Q_inverse(qvio));  // cppcheck-suppress misra-c2012-9.3
				//lsh_printf("mag : %7.1f  %7.1f  %7.1f\r\n",mag_in_frd.data[0], mag_in_frd.data[1], mag_in_frd.data[2]);

				glahrs_apply_mag(&att_estimator,mag_in_frd);
            }
            
            /* only run attitude estimating in 50Hz to 2000Hz  */
            if((dt > 0.0005f) && (dt < 0.02f)){
                glahrs_update(&att_estimator,dt);
            }
            
            att.eulur     = att_estimator.eulur;
            att.rate      = att_estimator.gyro;
            att.q         = att_estimator.q;
            att.timestamp = now;

            (void)orb_publish(att_topic, &att, sizeof(att));

            if(att_est_print_times > 0U){
                if(print_timer == 0U){
                    att_est_print_times = att_est_print_times - 1U;
                    print_timer = 500;
                    lsh_printf("[ATT] att: %5.1f %5.1f %5.1f\r\n", att.eulur.data[0], att.eulur.data[1], att.eulur.data[2]);
                }else{
                    print_timer = print_timer - 1U;
                }
            }
            
        }else{
            lsh_printf("[ATT EST]imu data lost\r\n");
            lt_sleep(10);
        }
    }
}


void att_est_start(void)
{
    char att_thread_name[] = "ATT EST";  // cppcheck-suppress misra-c2012-7.4
    (void)lt_thread_create(att_est_thread,att_thread_name,768,NULL,19);
}

int att_est_main(int argc,char *argv[])  // cppcheck-suppress misra-c2012-8.7
{
    (void)argc;
    char start_cmd[] = "start";  // cppcheck-suppress misra-c2012-7.4
    if(strcmp(argv[1],start_cmd) == 0){
        lsh_printf("starting att est\r\n");
        att_est_exit = false;
        att_est_start();
    }else{
        char show_cmd[] = "show";  // cppcheck-suppress misra-c2012-7.4
        if(strcmp(argv[1],show_cmd) == 0){
            att_est_print_times = 20;
        }
    }

    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}

LSH_REGISTER_CMD("att", att_est_main);
