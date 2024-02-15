#include "position_estimator.h"
#include "litos.h"
#include "lsh.h"
#include "string.h"
#include "attitude_estimator.h"
#include "hrtimer.h"
#include "baro.h"
#include "imu.h"
#include "ubx.h"
#include "uorb.h"
#include "lsh.h"
#include "pilink_pilot.h"
#include "quaternion.h"


struct inav_estimator_params_s inav_params = {
	.w_z_p_baro     = 1.5f,
	.w_z_v_baro     = 0.05f,
    
	.w_z_gps_p      = 0.0001f,
	.w_z_gps_v      = 0.01f,
	.w_gps_p        = 1.5f,
	.w_gps_v        = 2.0f,

    .w_vision_v     = 3.5f,
    .w_vision_p     = 3.5f,

    .w_acc_bias     = 0.0005f,
    
	.delay_gps      = 0.1f,
	.delay_vision   = 0.01f,
	.delay_baro     = 0.05f,
};

void pos_est_thread(void *argv)
{
    uint64_t now;
    uint64_t timestamp_last;

    float  dt;
    
    struct inav_estimator_s   pos_estimator;
    struct inav_local_pos_s   local_pos;
    
    struct attitude_s  att;
	struct imu_data_s  imu;
	struct baro_data_s baro;
	struct gps_info_s  gps_data;
    struct pilink_pilot_vio_s vio_data;
    
    orb_id_t imu_id;
    orb_id_t baro_id;
    orb_id_t att_id;
    orb_id_t gps_id;
    orb_id_t vio_id;
    
    orb_topic_t local_pos_topic;
	orb_topic_t estor_info_topic;

    imu_id  = orb_subscribe("imu");
    baro_id = orb_subscribe("baro");
    att_id  = orb_subscribe("attitude");
    gps_id  = orb_subscribe("gps");
    vio_id  = orb_subscribe("VIO");
    
    local_pos_topic  = orb_advertise("local_pos",sizeof(struct inav_local_pos_s));
	estor_info_topic = orb_advertise("pos_est_info",sizeof(struct position_estimator_info_s));
    
    inav_init(&pos_estimator, &inav_params, 200);

    int counter = 0;

    while(1){ 
        if(orb_copy(imu_id,&imu,sizeof(struct imu_data_s),0) > 0){
            inav_apply_acc(&pos_estimator,imu.acc);
            
            now = hrtimer_get_us();
            dt = 1e-6f * (float)(now - timestamp_last); 
            timestamp_last = now;
            
            if(dt > 0.05f){
                continue;
            }
            
            if(orb_copy(baro_id,&baro,sizeof(struct baro_data_s),0) > 0){
                //inav_apply_baro(&pos_estimator,baro.alt);
            }
            
            if(orb_copy(att_id,&att,sizeof(struct attitude_s),0) > 0){
                inav_apply_att(&pos_estimator,att.q);
            }

            if(orb_copy(vio_id, &vio_data, sizeof(struct pilink_pilot_vio_s), 0) > 0){
				struct inav_vision_report_s vio_report;
				vio_report.pos_ned  = vector3f_from_array(vio_data.pos);
				vio_report.vel_ned  = vector3f_from_array(vio_data.vel);
				vio_report.accuracy = vector3f_init(vio_data.accuracy[0], vio_data.accuracy[1], vio_data.accuracy[2]);

				inav_apply_vision(&pos_estimator,vio_report);
            }
            
            if(orb_copy(gps_id, &gps_data, sizeof(struct gps_info_s), 0) > 0){
                struct inav_gps_report_s gps_report;
                gps_report.alt   = gps_data.alt;
                gps_report.eph   = gps_data.eph;
                gps_report.epv   = gps_data.epv;
                gps_report.lat   = gps_data.lat;
                gps_report.lon   = gps_data.lon;
                gps_report.vel_ned.data[0]  = gps_data.vel_n_m_s;
                gps_report.vel_ned.data[1]  = gps_data.vel_e_m_s;
                gps_report.vel_ned.data[2]  = gps_data.vel_d_m_s;
                gps_report.fix_type    = gps_data.fix_type;
                inav_apply_gps(&pos_estimator, gps_report);
            }
            
            inav_update(&pos_estimator,dt);

            inav_get_local_pos(&pos_estimator,&local_pos);
            local_pos.timestamp    = now;

            struct position_estimator_info_s est_info;

			est_info.pos_gps  = pos_estimator.gps_in_ned;
			est_info.vel_gps  = pos_estimator.gps.vel_ned;
			est_info.pos_vio  = pos_estimator.vision.pos_ned;
			est_info.vel_vio  = pos_estimator.vision.vel_ned;

			est_info.pos_est  = pos_estimator.pos_est_ned;
			est_info.vel_est  = pos_estimator.vel_est_ned;

			est_info.acc      = pos_estimator.acc_ned; 
			est_info.acc_bias = pos_estimator.acc_bias_body;

            orb_publish(local_pos_topic,  &local_pos,sizeof(local_pos));
            orb_publish(estor_info_topic, &est_info, sizeof(est_info));
        }
        
        lt_msleep(5);
    }
}


void pos_est_start(void)
{
    lt_thread_create(pos_est_thread,(char *)"POS EST",4096,NULL,17);
}

int pos_est_main(int argc,char *argv[])
{
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("starting pos est\r\n");
        pos_est_start();
        return 0;
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}
