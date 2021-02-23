#ifndef _INAV_LIB_H_
#define _INAV_LIB_H_

#include "geo.h"
#include "stdio.h"
#include "quaternion.h"

#define INAV_DEBUG(s,...)	{printf(s,## __VA_ARGS__);}


#define INAV_EST_BUF_SIZE      200

#define GPS_EPH_EPV_MAX        8.0f
#define GPS_EPH_EPV_MIN        1.0f

#define GPS_EPH_EPV_VALID      2.5f


#define BARO_INIT_NUM          50

#define INAV_CONSTANTS_ONE_G		  9.80665f		/*  m/s^2 */

#define INAV_UPDATE_INTERVAL          0.005f   /* second */
#define INAV_GPS_TIMEOUT              1.0f
#define INAV_FLOW_TIMEOUT             0.2f
#define INAV_FLOW_QUALITY             0.5f
#define INAV_MIN_VALID_WEIGHT         0.00001f

struct inav_estimator_params_s{
	float w_z_p_baro;
	float w_z_v_baro;
	float w_z_gps_p;
	float w_z_gps_v;
	float w_z_vision_p;
	float w_z_lidar;
	float w_xy_acc;
	float w_xy_gps_p;
	float w_xy_gps_v;
	float w_xy_flow_v;
	float w_mocap_p;
	float w_xy_flow;
	float w_xy_res_v;
	float w_gps_flow;
	float w_acc_bias;
	float flow_k;
	float flow_q_min;
	float lidar_filt;
	float lidar_err;
	float land_t;
	float land_disp;
	float land_thr;
	int32_t no_vision;
	float delay_gps;
	float delay_flow;
	float delay_baro;
	float flow_module_offset_x;
	float flow_module_offset_y;
	int32_t disable_mocap;
} ;

struct inav_local_pos_s{
	struct vector3f_s pos;
	struct vector3f_s vel;
	struct vector3f_s acc;
	struct vector3f_s pos_int;

	float eph;
	float epv;

	bool pos_xy_valid;
	bool vel_xy_valid;
	bool pos_z_valid;

	map_projection_reference_s ref;
    uint64_t timestamp;
};

struct inav_gps_report_s{
	double lat;
	double lon;
	float  alt;
	float  eph;
	float  epv;
    
    struct vector3f_s vel_ned;

	bool vel_valid;
	int fix_type;
};

struct inav_flow_report_s{
	struct vector3f_s    vel_body;
	struct quaternion_s  q;
	float  xy_quality;
	float  z_quality;
};


struct inav_estimator_s{
    
    struct vector3f_s pos_est_ned;
    struct vector3f_s vel_est_ned;
    
    struct vector3f_s acc_ned ; // N E D
	struct vector3f_s acc_body ; //body
	struct vector3f_s acc_bias_body; // body frame

    struct vector3f_s   pos_est_buffer[INAV_EST_BUF_SIZE];
    struct vector3f_s   vel_est_buffer[INAV_EST_BUF_SIZE];
	struct quaternion_s q_buffer[INAV_EST_BUF_SIZE];
    int    buf_w_ptr;
    
    struct quaternion_s qacc; 
	bool   q_updated;
    
    bool  acc_updated;
	bool  pos_xy_est_valid;
	bool  vel_xy_est_valid;
	bool  pos_z_est_valid;

	map_projection_reference_s ref;
	float ref_alt;
	float eph;
	float epv;
	
	struct inav_gps_report_s gps;
	struct vector3f_s gps_in_ned;
    struct vector3f_s gps_pos_corr;
    struct vector3f_s gps_vel_corr;
	bool  gps_updated;
    
	float w_gps_xy;
	float w_gps_z;	 
	bool  gps_valid;		// GPS is valid
	float gps_check_timer;
	struct quaternion_s qgps; 

	struct inav_flow_report_s flow;
	float flow_check_timer;
	struct vector3f_s flow_vel_ned;
	struct vector3f_s flow_corr;
	struct quaternion_s qflow;
	bool  flow_valid;
	bool  flow_updated;

	bool  lidar_valid;
	bool  lidar_updated;
	bool  terrain_should_update;
	float lidar_distance;
	float baro_shift;
	float terrain;
	float dis_groud;
	float lidar_corr;
	
	struct inav_estimator_params_s params;
	float baro_corr_p;
	float baro_vel;
	float baro_corr_v;
	float baro_corr_dt;
	float baro_offset;
	float baro_alt;
	float baro_alt_last;
	float baro_updated;
	bool  baro_inited;
	int   baro_init_cnt;
	bool  baro_valid;
};

void inav_init(struct inav_estimator_s *est, struct inav_estimator_params_s *param);
void inav_apply_att(struct inav_estimator_s *est,struct quaternion_s q);
void inav_apply_acc(struct inav_estimator_s *est,struct vector3f_s acc);
void inav_apply_baro(struct inav_estimator_s *est,float baro_alt);
void inav_apply_gps(struct inav_estimator_s *est,struct inav_gps_report_s gps);
void inav_apply_flow(struct inav_estimator_s *est,struct inav_flow_report_s flow);
void inav_update(struct inav_estimator_s *est,float dt);
void inav_get_local_pos(struct inav_estimator_s *est,struct inav_local_pos_s *lp);

#endif
