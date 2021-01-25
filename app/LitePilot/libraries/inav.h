#ifndef _INAV_LIB_H_
#define _INAV_LIB_H_

#include "geo.h"
#include "stdio.h"


#define INAV_DEBUG(s,...)	{printf(s,## __VA_ARGS__);}


#define INAV_EST_BUF_SIZE      200

#define GPS_EPH_EPV_MAX        8.0f
#define GPS_EPH_EPV_MIN        1.0f

#define GPS_EPH_EPV_VALID      2.5f


#define BARO_INIT_NUM          200

#define INAV_CONSTANTS_ONE_G		  9.80665f		/*  m/s^2 */

#define INAV_UPDATE_INTERVAL          0.0025f   /* second */
#define INAV_GPS_TIMEOUT              1.0f
#define INAV_FLOW_TIMEOUT             0.2f
#define INAV_FLOW_QUALITY             0.5f
#define INAV_MIN_VALID_WEIGHT         0.00001f

typedef struct  {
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
} inav_estimator_params;

typedef struct{
	float pos[3];
	float vel[3];
	float acc[3];
	float pos_int[3];

	float eph;
	float epv;

	bool pos_xy_valid;
	bool vel_xy_valid;
	bool pos_z_valid;

	map_projection_reference_s ref;
}inav_local_pos;

typedef struct{
	double lat;
	double lon;
	float  alt;
	float  vel_ned[3];
	float  eph;
	float  epv;

	bool vel_valid;
	int fix_type;
}inav_gps_report;

typedef struct{
	float  vel_body[3];
	float  dcm[3][3];
	float  xy_quality;
	float  z_quality;
}inav_flow_report;

typedef struct{
	float a_lp2p[3];
	float b_lp2p[3];
	float delay_element_1;		// buffered sample -1
	float delay_element_2;		// buffered sample -2
} inav_iir_filter;


typedef struct{
	float x_est_ned[2];  //pos,vel; 
	float y_est_ned[2];  //pos,vel; 
	float z_est_ned[2];  //pos,vel; 

	bool  pos_xy_est_valid;
	bool  vel_xy_est_valid;
	bool  pos_z_est_valid;
	
	float pos_est_buffer[INAV_EST_BUF_SIZE][3][2];	// estimated position buffer
	float dcm_buffer[INAV_EST_BUF_SIZE][3][3]; // dcm buffer
	int   buf_w_ptr;

	float acc_ned[3] ; // N E D
	float acc_body[3] ; //body
	float acc_bias_body[3]; // body frame
	bool  acc_updated;

	inav_iir_filter acc_filter[3];
	
	float dcm[3][3] ;  
	bool  dcm_updated;

	map_projection_reference_s ref;
	float ref_alt;
	float eph;
	float epv;
	
	inav_gps_report gps;
	float gps_in_ned[3];
	float gps_corr[3][2];
	bool  gps_updated;
	float w_gps_xy;
	float w_gps_z;	 
	bool  gps_valid;		// GPS is valid
	float gps_check_timer;
	float gps_dcm[3][3] ;

	inav_flow_report flow;
	float flow_check_timer;
	float flow_vel_ned[3];
	float flow_corr[3];
	float flow_dcm[3][3] ;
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
	
	inav_estimator_params params;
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
}inav_estimator;

void inav_init(inav_estimator *est, inav_estimator_params *param);
void inav_apply_dcm(inav_estimator *est,float dcm[3][3]);
void inav_apply_acc(inav_estimator *est,float *acc);
void inav_apply_baro(inav_estimator *est,float baro_alt);
void inav_apply_gps(inav_estimator *est,inav_gps_report *gps);
void inav_apply_flow(inav_estimator *est,inav_flow_report *flow);
void inav_update(inav_estimator *est,float dt);
void inav_get_local_pos(inav_estimator *est,inav_local_pos *lp);

#endif
