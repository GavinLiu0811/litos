#ifndef _MC_ATT_CONTROL_H_
#define _MC_ATT_CONTROL_H_

#include "pid.h"
#include "lpfilter.h"

struct mc_att_controller_param_s{
    float att_max[3];
    float rate_max[3];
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

	float att_sp[3];
	float att_fb[3];
	float rate_sp[3];
	float rate_fb[3];
	float output[3];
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
void mc_att_controller_att_sp_set(struct mc_att_controller_s *controller,int channel,float sp);
void mc_att_controller_att_sp_get(struct mc_att_controller_s *controller,int channel,float *sp);
void mc_att_controller_attrate_sp_set(struct mc_att_controller_s *controller,int channel,float sp);
void mc_att_controller_attrate_sp_get(struct mc_att_controller_s *controller,int channel,float *sp);
void mc_att_controller_att_fb_set(struct mc_att_controller_s *controller,int channel,float fb);
void mc_att_controller_att_fb_get(struct mc_att_controller_s *controller,int channel,float *fb);
void mc_att_controller_attrate_fb_set(struct mc_att_controller_s *controller,int channel,float fb);
void mc_att_controller_attrate_fb_get(struct mc_att_controller_s *controller,int channel,float *fb);
void mc_att_controller_output_set(struct mc_att_controller_s *controller,float *output);
void mc_att_controller_output_get(struct mc_att_controller_s *controller,float *output);
void mc_att_controller_att_update(struct mc_att_controller_s *controller,float dt);
void mc_att_controller_rate_update(struct mc_att_controller_s *controller,float dt);


#endif
