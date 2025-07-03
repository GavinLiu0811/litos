#ifndef _INAV_LIB_H_
#define _INAV_LIB_H_

#include "geo.h"
#include "lpfilter.h"
#include "quaternion.h"
#include "lsh_cmd.h"
#include "app_pilink.h"

#define INAV_DEBUG(s,...)	{lsh_printf(s,## __VA_ARGS__);}


#define INAV_EST_BUF_SIZE      200

#define GPS_EPH_EPV_MAX        8.0f
#define GPS_EPH_EPV_MIN        1.0f

#define GPS_EPH_EPV_VALID      3.0f


#define BARO_INIT_NUM          50

#define INAV_CONSTANTS_ONE_G		  9.80665f		/*  m/s^2 */

#define INAV_UPDATE_INTERVAL          0.005f   /* second */
#define INAV_VISION_TIMEOUT           0.5f
#define INAV_VISION_VALID_ACCURACY    0.3f
#define INAV_GPS_TIMEOUT              1.0f

struct inav_estimator_params_s{
	float w_z_p_baro;
	float w_z_v_baro;

	float w_z_gps_p;
	float w_z_gps_v;
	
	float w_vision_v;
	float w_vision_p;

	float w_xy_acc;
	float w_gps_p;
	float w_gps_v;

	float w_acc_bias;

	float delay_gps;
	float delay_vision;
	float delay_baro;
} ;

struct inav_local_pos_s{
	struct vector3f_s pos;
	struct vector3f_s vel;
	struct vector3f_s acc;
	
	struct vector3f_s position_accuracy;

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

struct inav_vision_report_s{
	struct vector3f_s    pos_ned;
	struct vector3f_s    vel_ned;
	struct quaternion_s  q;
	struct vector3f_s    accuracy;
};

struct inav_estimator_s{
	struct inav_estimator_params_s params;
    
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
	
	struct vector3f_s position_accuracy;
	
	struct inav_gps_report_s gps;
	struct vector3f_s gps_in_ned;
    struct vector3f_s gps_pos_corr;
    struct vector3f_s gps_vel_corr;
	struct quaternion_s qgps; 
	
	float w_gps;
	float gps_check_timer;
	bool  gps_updated;
	bool  gps_valid;		// GPS is valid

	struct inav_vision_report_s vision;
	struct vector3f_s vision_pos_corr;
	struct vector3f_s vision_vel_corr;
	struct quaternion_s qvision;

	float vision_check_timer;
	bool  vision_valid;
	bool  vision_updated;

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

	struct lpfilter_s acc_filter[3];
	
};

void inav_init(struct inav_estimator_s *est, struct inav_estimator_params_s *param, int hz);
void inav_apply_att(struct inav_estimator_s *est,struct quaternion_s q);
void inav_apply_acc(struct inav_estimator_s *est,struct vector3f_s acc);
void inav_apply_baro(struct inav_estimator_s *est,float baro_alt);
void inav_apply_gps(struct inav_estimator_s *est,struct inav_gps_report_s gps);
void inav_apply_vision(struct inav_estimator_s *est,struct inav_vision_report_s flow);
void inav_update(struct inav_estimator_s *est,float dt);
void inav_get_local_pos(struct inav_estimator_s *est,struct inav_local_pos_s *lp);

#endif
