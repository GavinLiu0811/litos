#ifndef __PID_H_
#define __PID_H_


struct pid_param_s{
	float ki_threshold;
	float kp;			
	float ki;			
	float kd; 
	float kd_weight;
	float ki_max;     
	float ki_min;
};

struct pid_controller_s{
	struct pid_param_s params;
	
	float error_now;       
	float error_pre;    //error[-1]
	float error_last;   //error[-2]            

	float kp_val;           
	float ki_val;           
	float kd_val;  
	
	float output; 
} ;

void  pid_init(struct pid_controller_s *pid,struct pid_param_s *param);
float pid_calc_inc(struct pid_controller_s *pid,float goal,float feedback,float dt);
float pid_calc_loc(struct pid_controller_s *pid,float goal,float feedback,float dt);
void  pid_param_deinit(struct pid_param_s *param);
void  pid_params_set(struct pid_controller_s *pid,struct pid_param_s *param);
void  pid_params_get(struct pid_controller_s *pid,struct pid_param_s *param);
void  pid_reset(struct pid_controller_s *pid);

#endif
