#include "derivativelimiter.h"

void derivative_limiter_init(struct derivative_limiter_s *limiter,float derivative_max)
{
	limiter->derivative_max = derivative_max;
	limiter->data_inited = false;
}

float derivative_limiter_update(struct derivative_limiter_s *limiter,float input,float dt)
{
	float derivative;
	float output;
	
	if(limiter->data_inited == false){
		limiter->data_inited = true;
		limiter->input_last = input;
		return input;
	}

	derivative = (input - limiter->input_last) / dt;
	
	if(derivative > limiter->derivative_max){
		output = limiter->input_last + limiter->derivative_max * dt;
	}else if(derivative < -limiter->derivative_max){
		output = limiter->input_last - limiter->derivative_max * dt;
	}else{
		output = input;
	}
	limiter->input_last = output;
	return output;
	
}
