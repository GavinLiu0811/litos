#ifndef _ACTUATOR_H_
#define _ACTUATOR_H_

#include "board.h"
#include "device_types.h"

struct actuator_output_s{
	unsigned long long timestamp;
	struct pwm_data_s pwm;
};

void actuator_thread(void *argv);
void actuator_start(void);
int  actuator_main(int argc,char *argv[]);


#endif
