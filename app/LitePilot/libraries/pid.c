#include "mathlib.h"
#include "pid.h"
#include <stdio.h>
#include "string.h"

void  pid_init(struct pid_controller_s *pid,struct pid_param_s *param)
{
	if(pid == NULL){
		return;
	}
	
	memset(pid,0x0,sizeof(struct pid_controller_s));
	memcpy(&pid->params,param,sizeof(struct pid_param_s));
}

float pid_calc_inc(struct pid_controller_s *pid,float goal,float feedback,float dt)
{	
	pid->error_now = goal - feedback;
	
	if(dt < 10e-6f){
		/* dt is too small,do not run the controller */
		pid->error_last = pid->error_pre;
		pid->error_pre = pid->error_now;
	}else{
		pid->kp_val = pid->params.kp * (pid->error_now - pid->error_pre);
		pid->ki_val = pid->params.ki * pid->error_now * dt;
		pid->kd_val = pid->params.kd * (pid->error_now - 2 * pid->error_pre + pid->error_last) / dt;
		
		pid->output += pid->kp_val + pid->ki_val + pid->kd_val;
		
		pid->error_last = pid->error_pre;
		pid->error_pre = pid->error_now;
	}
	return pid->output;
}

float pid_calc_loc(struct pid_controller_s *pid,float goal,float feedback,float dt)

{
	float new_d_val = 0.0f;
	
	pid->error_now = goal - feedback;
	
	if(dt < 10e-6f){
		/* dt is too small,do not run the controller */
		pid->error_pre = pid->error_now;
		pid->error_last = pid->error_pre;
	}else{
		pid->kp_val = pid->params.kp * pid->error_now;
		
		if(pid->error_now > -pid->params.ki_threshold && pid->error_now < pid->params.ki_threshold){
			pid->ki_val += pid->params.ki * pid->error_now * dt;
			pid->ki_val = constrain_float(pid->ki_val,pid->params.ki_min,pid->params.ki_max);
		}
		
		new_d_val = (pid->error_now - pid->error_pre) * pid->params.kd / dt;
		pid->kd_val = new_d_val * pid->params.kd_weight + (1.0f - pid->params.kd_weight) * pid->kd_val;

		pid->output = pid->kp_val + pid->ki_val + pid->kd_val;
	}
	
	pid->error_pre = pid->error_now;
	pid->error_last = pid->error_pre;
	
	return pid->output;
}

void  pid_param_deinit(struct pid_param_s *param)
{
	memset(param,0x0,sizeof(struct pid_param_s));
	param->kd_weight    =  1.0f;
	param->ki_min       = -10e8f;
	param->ki_max       =  10e8f;
	param->ki_threshold =  10e8f;
}

void  pid_params_set(struct pid_controller_s *pid,struct pid_param_s *param)
{
	memcpy(&pid->params,param,sizeof(struct pid_param_s));
}

void  pid_params_get(struct pid_controller_s *pid,struct pid_param_s *param)
{
	memcpy(param,&pid->params,sizeof(struct pid_param_s));
}

void  pid_reset(struct pid_controller_s *pid)
{
	pid->error_now = 0.0f;
	pid->error_pre = 0.0f;
	pid->error_last = 0.0f;
	pid->output = 0;
	pid->ki_val = 0;
	pid->ki_val = constrain_float(pid->ki_val,pid->params.ki_min,pid->params.ki_max);
	pid->kd_val = 0;
}
