#include "string.h"
#include "mc_att_control.h"
#include "mathlib.h"	

void mc_att_controller_init(struct mc_att_controller_s *controller,float run_rate)
{
	int i;
	memset(controller,0x00,sizeof(struct mc_att_controller_s));

	for(i = 0;i < 3;i++){ 
	    lpfilter_init(&controller->att_gyro_filter[i],run_rate,5.f);
	    controller->param.rate_max[i] = 5.0f;
	    controller->param.att_max[i] = 0.7f;
	}
	controller->param.rate_max[2] = 2.0f;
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
												int channel,float sp)
{
	if(channel < 0 || channel > 2){
		return;
	}
	controller->att_sp[channel] = sp;
}

void mc_att_controller_att_sp_get(struct mc_att_controller_s *controller,
												int channel,float *sp)
{	
	if(channel < 0 || channel > 2){
		return;
	}
	*sp  = controller->att_sp[channel];
}

void mc_att_controller_attrate_sp_set(struct mc_att_controller_s *controller,
													int channel,float sp)
{
	if(channel < 0 || channel > 2){
		return;
	}
	controller->rate_sp[channel] = sp;
}

void mc_att_controller_attrate_sp_get(struct mc_att_controller_s *controller,
													int channel,float *sp)
{
	if(channel < 0 || channel > 2){
		return;
	}
	*sp  = controller->rate_sp[channel];
}

void mc_att_controller_att_fb_set(struct mc_att_controller_s *controller,
												int channel,float fb)
{
	if(channel < 0 || channel > 2){
		return;
	}
	controller->att_fb[channel] = fb;
}

void mc_att_controller_att_fb_get(struct mc_att_controller_s *controller,
												int channel,float *fb)
{
	if(channel < 0 || channel > 2){
		return;
	}
	*fb  = controller->att_fb[channel];
}

void mc_att_controller_attrate_fb_set(struct mc_att_controller_s *controller,
													int channel,float fb)
{

	if(channel < 0 || channel > 2){
			return;
		}
	controller->rate_fb[channel] = fb;
}

void mc_att_controller_attrate_fb_get(struct mc_att_controller_s *controller,
													int channel,float *fb)
{
	if(channel < 0 || channel > 2){
		return;
	}
	*fb  = controller->rate_fb[channel];
}

void mc_att_controller_output_set(struct mc_att_controller_s *controller,float *output)
{
	int i;
	for(i = 0;i < 3;i++){
		if(controller->rate_pid[i].params.ki > 0.0f){
			controller->rate_pid[i].ki_val = output[i] / controller->rate_pid[i].params.ki;
			controller->rate_pid[i].ki_val = constrain_float(controller->rate_pid[i].ki_val,
						controller->rate_pid[i].params.ki_min,controller->rate_pid[i].params.ki_max);
			controller->output[i] = controller->rate_pid[i].ki_val;
		}else{
			controller->output[i] = output[i];
		}
	}
}

void mc_att_controller_output_get(struct mc_att_controller_s *controller,float *output)
{
	int i;
	for(i = 0;i < 3;i++){
		output[i] = controller->output[i]; 
	}
}

void mc_att_controller_att_update(struct mc_att_controller_s *controller,float dt)
{
	int i;

	for(i = 0;i < 2;i++){
        controller->att_sp[i] = constrain_float(controller->att_sp[i],-controller->param.att_max[i],controller->param.att_max[i]);
	}

	for(i = 0;i < 2;i++){
		controller->rate_sp[i]= pid_calc_loc(&controller->att_pid[i],
			controller->att_sp[i],controller->att_fb[i],dt);
	}

	if((controller->att_sp[2] - controller->att_fb[2]) > M_PI_F){
		controller->rate_sp[2]= pid_calc_loc(&controller->att_pid[2],
			controller->att_sp[2] - M_PI_F * 2.0f,controller->att_fb[2],dt);
	}else if((controller->att_sp[2] - controller->att_fb[2]) < -M_PI_F){
        controller->rate_sp[2]= pid_calc_loc(&controller->att_pid[2],
                controller->att_sp[2] + M_PI_F * 2.0f,controller->att_fb[2],dt);
    }else{
		controller->rate_sp[2]= pid_calc_loc(&controller->att_pid[2],
			controller->att_sp[2],controller->att_fb[2],dt);
	} 

	for(i = 0;i < 3;i++){
        controller->rate_sp[i] = constrain_float(controller->rate_sp[i],-controller->param.rate_max[i],controller->param.rate_max[i]);
	}
}

void mc_att_controller_rate_update(struct mc_att_controller_s *controller,float dt)
{
    int i;
    
//	for(i = 0;i < 3;i++){
//		controller->rate_fb[i] = lpfilter_update(&controller->att_gyro_filter[i],controller->rate_fb[i]);
//	}
	
	for(i = 0;i < 3;i++){
		controller->output[i] = pid_calc_loc(&controller->rate_pid[i],
			controller->rate_sp[i],controller->rate_fb[i],dt);
	}
}


