#include "mc_pos_control.h"
#include "mathlib.h"
#include "string.h"
#include "quaternion.h"

void mc_pos_controller_init(struct mc_pos_controller_s *controller,float run_rate)
{
	memset(controller,0x00,sizeof(struct mc_pos_controller_s));
    derivative_limiter_init(&controller->acc_sp_limiter[0],1.0f);
    derivative_limiter_init(&controller->acc_sp_limiter[1],1.0f);
    derivative_limiter_init(&controller->acc_sp_limiter[2],1.0f);

    controller->param.vel_sp_xy_max = 3.0f;
	controller->param.vel_sp_z_max = 3.0f;
	controller->param.acc_sp_max = 1.0f;
}

void mc_pos_controller_reinit(struct mc_pos_controller_s *controller)
{
	int i;
	for(i = 0;i < 3;i++){
		pid_reset(&(controller->pos_pid[i]));
		pid_reset(&(controller->vel_pid[i]));
	}
}
void mc_pos_controller_pos_pid_set(struct mc_pos_controller_s *controller,int channel,struct pid_param_s *param)
{
	if(channel < 0 || channel > 2){
		return;
	}
	memcpy(&(controller->pos_pid[channel].params),param,sizeof(struct pid_param_s));
}
void mc_pos_controller_pos_pid_get(struct mc_pos_controller_s *controller,int channel,struct pid_param_s *param)
{
	if(channel < 0 || channel > 2){
		return;
	}

	memcpy(param,&(controller->pos_pid[channel].params),sizeof(struct pid_param_s));		
}
void mc_pos_controller_vel_pid_set(struct mc_pos_controller_s *controller,int channel,struct pid_param_s *param)
{
	
	if(channel < 0 || channel > 2){
		return;
	}
	memcpy(&(controller->vel_pid[channel].params),param,sizeof(struct pid_param_s));
}

void mc_pos_controller_vel_pid_get(struct mc_pos_controller_s *controller,int channel,struct pid_param_s *param)
{	
	if(channel < 0 || channel > 2){
		return;
	}

	memcpy(param,&(controller->vel_pid[channel].params),sizeof(struct pid_param_s));		
}

void mc_pos_controller_pos_sp_set(struct mc_pos_controller_s *controller,int channel,float sp)
{
	if(channel < 0 || channel > 2){
		return;
	}
	controller->pos_sp[channel] = sp;
}
void mc_pos_controller_pos_sp_get(struct mc_pos_controller_s *controller,int channel,float *sp)
{
	
	if(channel < 0 || channel > 2){
		return;
	}
	*sp  = controller->pos_sp[channel];
}

void mc_pos_controller_vel_sp_set(struct mc_pos_controller_s *controller,int channel,float sp)
{
	if(channel < 0 || channel > 2){
		return;
	}
	controller->vel_sp_ned[channel] = sp;
	controller->acc_sp_limiter[channel].input_last = sp;
}

void mc_pos_controller_vel_sp_get(struct mc_pos_controller_s *controller,int channel,float *sp)
{
	if(channel < 0 || channel > 2){
		return;
	}
	*sp  = controller->vel_sp_ned[channel];
}

void mc_pos_controller_pos_fb_set(struct mc_pos_controller_s *controller,int channel,float fb)
{
	if(channel < 0 || channel > 2){
		return;
	}
	controller->pos_fb[channel] = fb;
}

void mc_pos_controller_pos_fb_get(struct mc_pos_controller_s *controller,int channel,float *fb)
{
	if(channel < 0 || channel > 2){
		return;
	}
	*fb = controller->pos_fb[channel];
}

void mc_pos_controller_vel_fb_set(struct mc_pos_controller_s *controller,int channel,float fb)
{
	if(channel < 0 || channel > 2){
		return;
	}
	controller->vel_fb_ned[channel] = fb;
}

void mc_pos_controller_vel_fb_get(struct mc_pos_controller_s *controller,int channel,float *fb)
{
	if(channel < 0 || channel > 2){
		return;
	}
	*fb = controller->vel_fb_ned[channel];
}

void mc_pos_controller_att_set(struct mc_pos_controller_s *controller,float roll,float pitch,float yaw)
{
	controller->roll  = roll;
	controller->pitch = pitch;
	controller->yaw   = yaw;
}

void mc_pos_controller_acc_set(struct mc_pos_controller_s *controller,float *acc)
{
	controller->accel_ned[0] = acc[0];
	controller->accel_ned[1] = acc[1];
	controller->accel_ned[2] = acc[2];
}

void mc_pos_controller_output_set(struct mc_pos_controller_s *controller,int channel,float output)
{
    if(channel < 0 || channel > 2){
		return;
	}
	if(controller->vel_pid[channel].params.ki > 0.0f){
		controller->vel_pid[channel].ki_val = output / controller->vel_pid[channel].params.ki;
		controller->vel_pid[channel].ki_val = constrain_float(controller->vel_pid[channel].ki_val,
					controller->vel_pid[channel].params.ki_min,controller->vel_pid[channel].params.ki_max);
		controller->output[channel] = controller->vel_pid[channel].ki_val;
	}else{
		controller->output[channel] = output;
	}
}
void mc_pos_controller_output_get(struct mc_pos_controller_s *controller,int channel,float *output)
{
    if(channel < 0 || channel > 2){
		return;
	}
	*output = controller->output[channel]; 
}

void mc_pos_controller_pos_update(struct mc_pos_controller_s *controller,float dt)
{
    int i;

	for(i = 0;i < 3;i++){
		controller->vel_sp_ned[i] = pid_calc_loc(&controller->pos_pid[i],
			controller->pos_sp[i],controller->pos_fb[i],dt);
	}
			
	float _vel_sp_length = length2f(controller->vel_sp_ned[0],controller->vel_sp_ned[1]); 

	if(_vel_sp_length > controller->param.vel_sp_xy_max){
		for(i = 0;i < 2;i++){
			controller->vel_sp_ned[i] = controller->vel_sp_ned[i] / _vel_sp_length * controller->param.vel_sp_xy_max;
		}
	}
}

void mc_pos_controller_vel_update(struct mc_pos_controller_s *controller,float dt)
{
    int i;
    struct quaternion_s q;
    struct eulur_s e;
    struct vector3f_s sp_body;

    if(controller->vel_sp_ned[2] > controller->param.vel_sp_z_max){
	    controller->vel_sp_ned[2] = controller->param.vel_sp_z_max;
	}else if(controller->vel_sp_ned[2] < -controller->param.vel_sp_z_max) {
        controller->vel_sp_ned[2] = -controller->param.vel_sp_z_max;
	}

    for(i = 0; i < 3; i++){
		controller->vel_sp_ned[i] = derivative_limiter_update(&controller->acc_sp_limiter[i],controller->vel_sp_ned[i],dt);
	}
    
	for(i = 0;i < 3;i++){
		controller->thrust_sp_ned[i] = pid_calc_loc(&controller->vel_pid[i],
			controller->vel_sp_ned[i],controller->vel_fb_ned[i],dt);
	}

	e.roll = 0;
    e.pitch = 0;
    e.yaw = controller->yaw;
    q = Q_from_eulur(e);
    
    sp_body.x = controller->thrust_sp_ned[0];
    sp_body.y = controller->thrust_sp_ned[1];
    sp_body.z = controller->thrust_sp_ned[2];
    
    sp_body = Q_rotate(sp_body,q);

    controller->thrust_sp_body[0] = sp_body.x;
    controller->thrust_sp_body[1] = sp_body.y;
    controller->thrust_sp_body[2] = sp_body.z;

	controller->output[0] =  atan2(controller->thrust_sp_body[1] , 9.8f);
    controller->output[1] = -atan2(controller->thrust_sp_body[0] , 9.8f);
	controller->output[2] = controller->thrust_sp_ned[2]; 
}

void mc_pos_controller_param_set(struct mc_pos_controller_s *controller,struct mc_pos_controller_param_s *param)
{
    memcpy(&controller->param,param,sizeof(struct mc_pos_controller_param_s));
}

void mc_pos_controller_param_get(struct mc_pos_controller_s *controller,struct mc_pos_controller_param_s *param)
{
    memcpy(param,&controller->param,sizeof(struct mc_pos_controller_param_s));
}
