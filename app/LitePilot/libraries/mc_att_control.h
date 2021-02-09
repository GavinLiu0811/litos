#ifndef _MC_ATT_CONTROL_H_
#define _MC_ATT_CONTROL_H_

#include "pid.h"
#include "lpfilter.h"
#include "vector.h"

struct mc_att_controller_param_s{
    struct vector3f_s att_max;
    struct vector3f_s rate_max;
};


struct mc_att_controller_s{

    /* 	
		0 - roll, 
		1 - pitch, 
		2 - yaw 
	*/
	
	struct pid_controller_s att_pid[3];
	struct pid_controller_s rate_pid[3];

	struct mc_att_controller_param_s param;

	struct vector3f_s att_sp;
	struct vector3f_s att_fb;
	struct vector3f_s rate_sp;
	struct vector3f_s rate_fb;
	struct vector3f_s output;
	struct lpfilter_s att_gyro_filter[3];
};

void mc_att_controller_init(struct mc_att_controller_s *controller,float run_rate);
void mc_att_controller_reinit(struct mc_att_controller_s *controller);

void mc_att_controller_param_set(struct mc_att_controller_s *controller,struct mc_att_controller_param_s *param);
void mc_att_controller_param_get(struct mc_att_controller_s *controller,struct mc_att_controller_param_s *param);

void mc_att_controller_att_pid_set(struct mc_att_controller_s *controller,int channel,struct pid_param_s *param);
void mc_att_controller_att_pid_get(struct mc_att_controller_s *controller,int channel,struct pid_param_s *param);
void mc_att_controller_attrate_pid_set(struct mc_att_controller_s *controller,int channel,struct pid_param_s *param);
void mc_att_controller_attrate_pid_set(struct mc_att_controller_s *controller,int channel,struct pid_param_s *param);

void mc_att_controller_att_sp_set(struct mc_att_controller_s *controller,struct vector3f_s sp);
void mc_att_controller_att_sp_get(struct mc_att_controller_s *controller,struct vector3f_s *sp);
void mc_att_controller_attrate_sp_set(struct mc_att_controller_s *controller,struct vector3f_s sp);
void mc_att_controller_attrate_sp_get(struct mc_att_controller_s *controller,struct vector3f_s *sp);
void mc_att_controller_att_fb_set(struct mc_att_controller_s *controller,struct vector3f_s fb);
void mc_att_controller_att_fb_get(struct mc_att_controller_s *controller,struct vector3f_s *fb);
void mc_att_controller_attrate_fb_set(struct mc_att_controller_s *controller,struct vector3f_s fb);
void mc_att_controller_attrate_fb_get(struct mc_att_controller_s *controller,struct vector3f_s *fb);
void mc_att_controller_output_set(struct mc_att_controller_s *controller,struct vector3f_s output);
void mc_att_controller_output_get(struct mc_att_controller_s *controller,struct vector3f_s *output);

void mc_att_controller_att_update(struct mc_att_controller_s *controller,float dt);
void mc_att_controller_rate_update(struct mc_att_controller_s *controller,float dt);


#endif
