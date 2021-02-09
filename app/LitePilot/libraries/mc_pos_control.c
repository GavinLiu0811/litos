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

void mc_pos_controller_pos_sp_set(struct mc_pos_controller_s *controller,struct vector3f_s sp)
{
	controller->pos_sp = sp;
}
void mc_pos_controller_pos_sp_get(struct mc_pos_controller_s *controller,struct vector3f_s *sp)
{
	
	*sp  = controller->pos_sp;
}

void mc_pos_controller_vel_sp_set(struct mc_pos_controller_s *controller,struct vector3f_s sp)
{
    int i;
	controller->vel_sp_ned = sp;
    
    for(i = 0; i < 3; i++){
        controller->acc_sp_limiter[i].input_last = sp.data[i];
    }
}

void mc_pos_controller_vel_sp_get(struct mc_pos_controller_s *controller,struct vector3f_s *sp)
{
	*sp  = controller->vel_sp_ned;
}

void mc_pos_controller_pos_fb_set(struct mc_pos_controller_s *controller,struct vector3f_s fb)
{
	controller->pos_fb = fb;
}

void mc_pos_controller_pos_fb_get(struct mc_pos_controller_s *controller,struct vector3f_s *fb)
{
	*fb = controller->pos_fb;
}

void mc_pos_controller_vel_fb_set(struct mc_pos_controller_s *controller,struct vector3f_s fb)
{
	controller->vel_fb_ned = fb;
}

void mc_pos_controller_vel_fb_get(struct mc_pos_controller_s *controller,struct vector3f_s *fb)
{
	*fb = controller->vel_fb_ned;
}

void mc_pos_controller_att_set(struct mc_pos_controller_s *controller,struct quaternion_s q)
{
	controller->q = q;
}

void mc_pos_controller_acc_set(struct mc_pos_controller_s *controller,struct vector3f_s acc)
{
	controller->accel_ned = acc;
}

void mc_pos_controller_output_set(struct mc_pos_controller_s *controller,struct vector3f_s output)
{
    int i;
    
    for(i = 0; i < 3;i++){
        if(controller->vel_pid[i].params.ki > 0.0f){
            controller->vel_pid[i].ki_val = output.data[i] / controller->vel_pid[i].params.ki;
            controller->vel_pid[i].ki_val = constrain_float(controller->vel_pid[i].ki_val,
                        controller->vel_pid[i].params.ki_min,controller->vel_pid[i].params.ki_max);
            controller->output.data[i] = controller->vel_pid[i].ki_val;
        }else{
            controller->output.data[i] = output.data[i];
        }
    }
}
void mc_pos_controller_output_get(struct mc_pos_controller_s *controller,struct vector3f_s *output)
{

	*output = controller->output; 
}

void mc_pos_controller_pos_update(struct mc_pos_controller_s *controller,float dt)
{
    int i;

	for(i = 0;i < 3;i++){
		controller->vel_sp_ned.data[i] = pid_calc_loc(&controller->pos_pid[i],
			controller->pos_sp.data[i],controller->pos_fb.data[i],dt);
	}
			
	float _vel_sp_length = length2f(controller->vel_sp_ned.data[0],controller->vel_sp_ned.data[1]); 

	if(_vel_sp_length > controller->param.vel_sp_xy_max){
		for(i = 0;i < 2;i++){
			controller->vel_sp_ned.data[i] = controller->vel_sp_ned.data[i] / _vel_sp_length * controller->param.vel_sp_xy_max;
		}
	}
}

void mc_pos_controller_vel_update(struct mc_pos_controller_s *controller,float dt)
{
    int i;
    struct eulur_s e;
    struct vector3f_s sp_body;

    if(controller->vel_sp_ned.data[2] > controller->param.vel_sp_z_max){
	    controller->vel_sp_ned.data[2] = controller->param.vel_sp_z_max;
	}else if(controller->vel_sp_ned.data[2] < -controller->param.vel_sp_z_max) {
        controller->vel_sp_ned.data[2] = -controller->param.vel_sp_z_max;
	}

    for(i = 0; i < 3; i++){
		controller->vel_sp_ned.data[i] = derivative_limiter_update(&controller->acc_sp_limiter[i],controller->vel_sp_ned.data[i],dt);
	}
    
	for(i = 0;i < 3;i++){
		controller->force_sp_ned.data[i] = pid_calc_loc(&controller->vel_pid[i],
			controller->vel_sp_ned.data[i],controller->vel_fb_ned.data[i],dt);
	}

    e = Q_to_eulur(controller->q);
    e.roll = 0;
    e.pitch = 0;
    
    controller->force_sp_body = Q_rotate(controller->force_sp_ned,Q_from_eulur(e));

	controller->output.data[0] =  atan2(controller->force_sp_body.data[1] , 9.8f);
    controller->output.data[1] = -atan2(controller->force_sp_body.data[0] , 9.8f);
	controller->output.data[2] = controller->force_sp_ned.data[2]; 
}

void mc_pos_controller_param_set(struct mc_pos_controller_s *controller,struct mc_pos_controller_param_s *param)
{
    memcpy(&controller->param,param,sizeof(struct mc_pos_controller_param_s));
}

void mc_pos_controller_param_get(struct mc_pos_controller_s *controller,struct mc_pos_controller_param_s *param)
{
    memcpy(param,&controller->param,sizeof(struct mc_pos_controller_param_s));
}
