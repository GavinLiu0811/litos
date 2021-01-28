#ifndef _ACTUATOR_H_
#define _ACTUATOR_H_


#define PWM_OUTPUT_CHANNEL_NUM 6

void actuator_thread(void *argv);
void actuator_start(void);
int  actuator_main(int argc,char *argv[]);


#endif
