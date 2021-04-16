#include "pos_est.h"
#include "litos.h"
#include "lsh.h"
#include "string.h"
#include "att_est.h"
#include "hrtimer.h"
#include "baro.h"
#include "imu.h"
#include "ubx.h"
#include "uorb.h"
#include "lsh.h"

struct inav_estimator_params_s inav_params = {
	.w_z_p_baro     = 0.6f,
	.w_z_v_baro     = 0.1f,
	.w_z_gps_p      = 0.0001f,
	.w_z_gps_v      = 0.01f,
	.w_z_vision_p   = 5.0f,
	.w_z_lidar      = 3.0f,
	.w_xy_acc       = 1.0f,
	.w_xy_gps_p     = 1.2f,
	.w_xy_gps_v     = 2.0f,
	.w_xy_flow_v    = 1.0f,
	.w_mocap_p      = 10.0f,
	.w_xy_flow      = 3.0f,
	.w_xy_res_v     = 0.5f,
	.w_gps_flow     = 0.1f,
	.w_acc_bias     = 0.0005f,
	.flow_k         = 0.15f,
	.flow_q_min     = 0.3f,
	.lidar_filt     = 0.05f,
	.lidar_err      = 0.5f,
	.land_t         = 3.0f,
	.land_disp      = 0.7f,
	.land_thr       = 0.2f,
	.no_vision      = 0,
	.delay_gps      = 0.1f,
	.delay_flow     = 0.1f,
	.delay_baro     = 0.05f,
	.flow_module_offset_x = 0.0f,
	.flow_module_offset_y = 0.0f,
	.disable_mocap   = 0
};

void pos_est_thread(void *argv)
{
    uint64_t now;
    uint64_t timestamp_last;
    float dt;
    
    struct inav_estimator_s   pos_estimator;
    struct inav_gps_report_s  gps_report;
    struct inav_local_pos_s   local_pos;
    
    struct attitude_s  att;
	struct imu_data_s  imu;
	struct baro_data_s baro;
	struct gps_info_s  gps_data;
	
    
    orb_id_t imu_id;
    orb_id_t baro_id;
    orb_id_t att_id;
    orb_id_t gps_id;
    
    orb_topic_t local_pos_topic;

    imu_id  = orb_subscribe("imu");
    baro_id = orb_subscribe("baro");
    att_id  = orb_subscribe("att");
    gps_id  = orb_subscribe("gps");
    
    local_pos_topic = orb_advertise("local_pos",sizeof(struct inav_local_pos_s));
    
    inav_init(&pos_estimator,&inav_params);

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
                inav_apply_baro(&pos_estimator,baro.alt);
            }
            
            if(orb_copy(att_id,&att,sizeof(struct attitude_s),0) > 0){
                inav_apply_att(&pos_estimator,att.q);
            }
            
            if(orb_copy(gps_id,&gps_data,sizeof(struct gps_info_s),0) > 0){
                gps_report.lat = (double)(gps_data.lat) * 1e-7;
                gps_report.lon = (double)(gps_data.lon) * 1e-7;
                gps_report.alt = gps_data.alt;
                gps_report.eph = gps_data.eph;
                gps_report.epv = gps_data.epv;
                gps_report.fix_type  = gps_data.fix_type;
                gps_report.vel_ned   = vector3f_init(gps_data.vel_n_m_s,gps_data.vel_e_m_s,gps_data.vel_d_m_s);
                gps_report.vel_valid = gps_data.vel_ned_valid;
                
                inav_apply_gps(&pos_estimator,gps_report);
            }
            
            inav_update(&pos_estimator,dt);
            
            local_pos.pos = pos_estimator.pos_est_ned;
            local_pos.vel = pos_estimator.vel_est_ned;
            local_pos.acc = pos_estimator.acc_ned;
            local_pos.ref = pos_estimator.ref;
            local_pos.eph = pos_estimator.eph;
            local_pos.epv = pos_estimator.epv;
            local_pos.pos_xy_valid = pos_estimator.pos_xy_est_valid;
            local_pos.pos_z_valid  = pos_estimator.pos_z_est_valid;
            local_pos.vel_xy_valid = pos_estimator.vel_xy_est_valid;
            local_pos.timestamp    = now;
            
            orb_publish(local_pos_topic,&local_pos,sizeof(local_pos));
        }
        
        lt_msleep(10);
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
