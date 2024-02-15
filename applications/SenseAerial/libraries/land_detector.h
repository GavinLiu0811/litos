#ifndef _LAND_DETECTOR_H_
#define _LAND_DETECTOR_H_

#include "lpfilter.h"

enum land_reason_e{
	LAND_DETECTED_BY_VEL = 0,
	LAND_DETECTED_BY_ACC,
	LAND_DETECTED_BY_THR,
	LAND_DETECTED_BY_BARO,
	LAND_DETECTED_BY_IR,
};

enum land_status_e{
	LAND_STATUS_INAIR = 0,
	LAND_STATUS_NEARLAND,
	LAND_STATUS_LANDED,
};


struct land_detector_param_s{
	float acc_z_threshold;
	float thr_threshold;
	float vel_z_threshold;
	float vel_check_timeout;
	float thr_check_timeout;
	float baro_vel_threshold;
};

struct land_detector_s{
	float vel_check_timer;
	float thr_check_timer;
	float baro_alt_last;
	float baro_alt;
	float baro_inited;
	struct lpfilter_s baro_filter;
	struct land_detector_param_s param;

	float acc_z;
	float vel_z;
	float vel_b;
	float thr;

	enum land_status_e land_status;
	enum land_reason_e reason;
};

void land_detector_init(struct land_detector_s *detector,struct land_detector_param_s *param,float runrate);

void land_detector_apply_baro(struct land_detector_s *detector,float alt, float vel);
void land_detector_apply_acc(struct land_detector_s *detector, float acc);
void land_detector_apply_thr(struct land_detector_s *detector, float thr);
void land_detector_apply_vel(struct land_detector_s *detector, float vel);
void land_detector_update(struct land_detector_s *detector,    float dt);

enum land_status_e land_detector_get_status(struct land_detector_s *detector);
enum land_reason_e land_detector_get_reason(struct land_detector_s *detector);


#endif
