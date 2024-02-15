#include "land_detector.h"
#include "string.h"

void land_detector_init(struct land_detector_s *detector,struct land_detector_param_s *param,float runrate)
{
    detector->thr_check_timer = 0.0f;
	detector->vel_check_timer = 0.0f;
	detector->land_status = LAND_STATUS_INAIR;
	detector->baro_inited = false;
	memcpy(&detector->param, param, sizeof(struct land_detector_param_s));

	lpfilter_init(&detector->baro_filter, runrate, 5);
}

void land_detector_apply_baro(struct land_detector_s *detector,float alt,float vel)
{
	detector->baro_alt = alt;
	detector->vel_b = vel;
}

void land_detector_apply_acc(struct land_detector_s *detector, float acc)
{
	detector->acc_z = acc;
}

void land_detector_apply_thr(struct land_detector_s *detector, float thr)
{
	detector->thr = thr;
}

void land_detector_apply_vel(struct land_detector_s *detector, float vel)
{
	detector->vel_z = vel;
}

void land_detector_update(struct land_detector_s *detector, float dt)
{
	if(fabs(detector->vel_z) < detector->param.vel_z_threshold){
		detector->vel_check_timer += dt;
	}else{
		detector->vel_check_timer = 0.0f;
	}
	
	if(detector->thr < detector->param.thr_threshold){
		detector->thr_check_timer += dt;
	}else if(detector->thr > 0.80f){
		detector->land_status = LAND_STATUS_INAIR;
		detector->thr_check_timer = 0.0f;
	}else{
		detector->thr_check_timer = 0.0f;
	}
	
	if(detector->vel_check_timer > detector->param.vel_check_timeout){
		detector->reason = LAND_DETECTED_BY_VEL;
		detector->land_status = LAND_STATUS_LANDED;
	}

	if(detector->thr_check_timer > detector->param.thr_check_timeout){
		detector->reason = LAND_DETECTED_BY_THR;
		detector->land_status = LAND_STATUS_LANDED;
	}
		
	if(detector->vel_b < detector->param.baro_vel_threshold){
		detector->land_status = LAND_STATUS_NEARLAND;
	}

	if(detector->acc_z < detector->param.acc_z_threshold){
		detector->reason = LAND_DETECTED_BY_ACC;
		detector->land_status = LAND_STATUS_LANDED;
	}
	
}

enum land_status_e land_detector_get_status(struct land_detector_s *detector)
{
	return detector->land_status;
}

enum land_reason_e land_detector_get_reason(struct land_detector_s *detector)
{
	return detector->reason;
}

