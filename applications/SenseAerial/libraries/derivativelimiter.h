#ifndef _DERIVATIVELIMITER_H_
#define _DERIVATIVELIMITER_H_

#include "stdbool.h"

struct derivative_limiter_s{
	float derivative_max;
	float input_last;
	bool  data_inited;
};

void derivative_limiter_init(struct derivative_limiter_s *limiter,float derivative_max);
float derivative_limiter_update(struct derivative_limiter_s *limiter,float input,float dt);

#endif

