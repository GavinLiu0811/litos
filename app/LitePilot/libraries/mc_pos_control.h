#ifndef _MC_POS_CONTROL_H_
#define _MC_POS_CONTROL_H_

#include "pid.h"
#include "derivativelimiter.h"
#include "quaternion.h"

struct mc_pos_controller_param_s{
    float vel_sp_xy_max;
	float vel_sp_z_max;
	float acc_sp_max;
};

struct mc_pos_controller_s{

    /* 	
    		0 - north  
    		1 - east  
    		2 - down  
    */	
	
	struct pid_controller_s pos_pid[3];
	struct pid_controller_s vel_pid[3];

	struct derivative_limiter_s acc_sp_limiter[3];
	
	struct mc_pos_controller_param_s param;
	struct vector3f_s pos_sp;
	struct vector3f_s pos_fb;
	struct vector3f_s vel_sp_ned;
	struct vector3f_s vel_fb_ned;
	struct vector3f_s vel_sp_body;
	struct vector3f_s accel_ned;
	struct quaternion_s q;

	struct vector3f_s force_sp_ned;
	struct vector3f_s force_sp_body;
	struct vector3f_s output;
};

void mc_pos_controller_init(struct mc_pos_controller_s *controller,float run_rate);
void mc_pos_controller_reinit(struct mc_pos_controller_s *controller);
void mc_pos_controller_pos_pid_set(struct mc_pos_controller_s *controller,int channel,struct pid_param_s *param);
void mc_pos_controller_pos_pid_get(struct mc_pos_controller_s *controller,int channel,struct pid_param_s *param);
void mc_pos_controller_vel_pid_set(struct mc_pos_controller_s *controller,int channel,struct pid_param_s *param);
void mc_pos_controller_vel_pid_set(struct mc_pos_controller_s *controller,int channel,struct pid_param_s *param);

void mc_pos_controller_pos_sp_set(struct mc_pos_controller_s *controller,struct vector3f_s sp);
void mc_pos_controller_pos_sp_get(struct mc_pos_controller_s *controller,struct vector3f_s *sp);
void mc_pos_controller_vel_sp_set(struct mc_pos_controller_s *controller,struct vector3f_s sp);
void mc_pos_controller_vel_sp_get(struct mc_pos_controller_s *controller,struct vector3f_s *sp);
void mc_pos_controller_pos_fb_set(struct mc_pos_controller_s *controller,struct vector3f_s fb);
void mc_pos_controller_pos_fb_get(struct mc_pos_controller_s *controller,struct vector3f_s *fb);
void mc_pos_controller_vel_fb_set(struct mc_pos_controller_s *controller,struct vector3f_s fb);
void mc_pos_controller_vel_fb_get(struct mc_pos_controller_s *controller,struct vector3f_s *fb);
void mc_pos_controller_att_set(struct mc_pos_controller_s *controller,struct quaternion_s q);
void mc_pos_controller_acc_set(struct mc_pos_controller_s *controller,struct vector3f_s acc);
void mc_pos_controller_output_set(struct mc_pos_controller_s *controller,struct vector3f_s output);
void mc_pos_controller_output_get(struct mc_pos_controller_s *controller,struct vector3f_s *output);
void mc_pos_controller_pos_update(struct mc_pos_controller_s *controller,float dt);
void mc_pos_controller_vel_update(struct mc_pos_controller_s *controller,float dt);
void mc_pos_controller_param_set(struct mc_pos_controller_s *controller,struct mc_pos_controller_param_s *param);
void mc_pos_controller_param_get(struct mc_pos_controller_s *controller,struct mc_pos_controller_param_s *param);

#endif
