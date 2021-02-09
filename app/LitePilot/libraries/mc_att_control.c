#include "string.h"
#include "mc_att_control.h"
#include "mathlib.h"	

void mc_att_controller_init(struct mc_att_controller_s *controller,float run_rate)
{
	int i;
	memset(controller,0x00,sizeof(struct mc_att_controller_s));

	for(i = 0;i < 3;i++){ 
	    lpfilter_init(&controller->att_gyro_filter[i],run_rate,5.f);
	    controller->param.rate_max = vector3f_init(5.f,5.f,5.f);
	    controller->param.att_max = vector3f_init(0.7f,0.7f,0.7f);
	}
	controller->param.rate_max.data[2] = 2.0f;
}

void mc_att_controller_reinit(struct mc_att_controller_s *controller)
{
	int i;
	for(i = 0;i < 3;i++){
		pid_reset(&(controller->att_pid[i]));
		pid_reset(&(controller->rate_pid[i]));
	}
}

void mc_att_controller_param_set(struct mc_att_controller_s *controller,struct mc_att_controller_param_s *param)
{
    memcpy(&(controller->param),param,sizeof(struct mc_att_controller_param_s));
}

void mc_att_controller_param_get(struct mc_att_controller_s *controller,struct mc_att_controller_param_s *param)
{
    memcpy(param,&(controller->param),sizeof(struct mc_att_controller_param_s));
}

void mc_att_controller_att_pid_set(struct mc_att_controller_s *controller,int channel,struct pid_param_s *param)
{
	if(channel < 0 || channel > 2){
		return;
	}
	memcpy(&(controller->att_pid[channel].params),param,sizeof(struct pid_param_s));
}
void mc_att_controller_att_pid_get(struct mc_att_controller_s *controller,int channel,struct pid_param_s *param)
{
	if(channel < 0 || channel > 2){
		return;
	}

	memcpy(param,&(controller->att_pid[channel].params),sizeof(struct pid_param_s));
}

void mc_att_controller_attrate_pid_set(struct mc_att_controller_s *controller,int channel,struct pid_param_s *param)
{
	if(channel < 0 || channel > 2){
		return;
	}

	memcpy(&(controller->rate_pid[channel].params),param,sizeof(struct pid_param_s));
}

void mc_att_controller_attrate_pid_get(struct mc_att_controller_s *controller,int channel,struct pid_param_s *param)
{
	if(channel < 0 || channel > 2){
		return;
	}
	memcpy(param,&(controller->rate_pid[channel].params),sizeof(struct pid_param_s));
}

void mc_att_controller_att_sp_set(struct mc_att_controller_s *controller,
												struct vector3f_s sp)
{
	controller->att_sp = sp;
}

void mc_att_controller_att_sp_get(struct mc_att_controller_s *controller,
												struct vector3f_s *sp)
{	

	*sp  = controller->att_sp;
}

void mc_att_controller_attrate_sp_set(struct mc_att_controller_s *controller,
													struct vector3f_s sp)
{
	controller->rate_sp = sp;
}

void mc_att_controller_attrate_sp_get(struct mc_att_controller_s *controller,
													struct vector3f_s *sp)
{
	*sp  = controller->rate_sp;
}

void mc_att_controller_att_fb_set(struct mc_att_controller_s *controller,
												struct vector3f_s fb)
{
	controller->att_fb = fb;
}

void mc_att_controller_att_fb_get(struct mc_att_controller_s *controller,
												struct vector3f_s *fb)
{
	*fb  = controller->att_fb;
}

void mc_att_controller_attrate_fb_set(struct mc_att_controller_s *controller,
													struct vector3f_s fb)
{

	controller->rate_fb = fb;
}

void mc_att_controller_attrate_fb_get(struct mc_att_controller_s *controller,
													struct vector3f_s *fb)
{
	*fb  = controller->rate_fb;
}

void mc_att_controller_output_set(struct mc_att_controller_s *controller,struct vector3f_s output)
{
	int i;
	for(i = 0;i < 3;i++){
		if(controller->rate_pid[i].params.ki > 0.0f){
			controller->rate_pid[i].ki_val = output.data[i] / controller->rate_pid[i].params.ki;
			controller->rate_pid[i].ki_val = constrain_float(controller->rate_pid[i].ki_val,
						controller->rate_pid[i].params.ki_min,controller->rate_pid[i].params.ki_max);
			controller->output.data[i] = controller->rate_pid[i].ki_val;
		}else{
			controller->output.data[i] = output.data[i];
		}
	}
}

void mc_att_controller_output_get(struct mc_att_controller_s *controller,struct vector3f_s *output)
{
	*output = controller->output; 
}

void mc_att_controller_att_update(struct mc_att_controller_s *controller,float dt)
{
	int i;

	for(i = 0;i < 2;i++){
        controller->att_sp.data[i] = constrain_float(controller->att_sp.data[i],-controller->param.att_max.data[i],controller->param.att_max.data[i]);
	}

	for(i = 0;i < 2;i++){
		controller->rate_sp.data[i]= pid_calc_loc(&controller->att_pid[i],
			controller->att_sp.data[i],controller->att_fb.data[i],dt);
	}

	if((controller->att_sp.data[2] - controller->att_fb.data[2]) > M_PI_F){
		controller->rate_sp.data[2]= pid_calc_loc(&controller->att_pid[2],
			controller->att_sp.data[2] - M_PI_F * 2.0f,controller->att_fb.data[2],dt);
	}else if((controller->att_sp.data[2] - controller->att_fb.data[2]) < -M_PI_F){
        controller->rate_sp.data[2]= pid_calc_loc(&controller->att_pid[2],
                controller->att_sp.data[2] + M_PI_F * 2.0f,controller->att_fb.data[2],dt);
    }else{
		controller->rate_sp.data[2]= pid_calc_loc(&controller->att_pid[2],
			controller->att_sp.data[2],controller->att_fb.data[2],dt);
	} 

	for(i = 0;i < 3;i++){
        controller->rate_sp.data[i] = constrain_float(controller->rate_sp.data[i],-controller->param.rate_max.data[i],controller->param.rate_max.data[i]);
	}
}

void mc_att_controller_rate_update(struct mc_att_controller_s *controller,float dt)
{
    int i;
	
	for(i = 0;i < 3;i++){
		controller->output.data[i] = pid_calc_loc(&controller->rate_pid[i],
			controller->rate_sp.data[i],controller->rate_fb.data[i],dt);
	}
}


