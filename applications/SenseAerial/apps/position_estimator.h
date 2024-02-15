#ifndef _POS_EST_H_
#define _POS_EST_H_

#include <stdbool.h>
#include <stdint.h>

#include "inav.h"
#include "vector.h"

struct position_estimator_info_s{
    unsigned long long timestamp;
    struct vector3f_s pos_gps;
	struct vector3f_s vel_gps;
	struct vector3f_s pos_vio;
	struct vector3f_s vel_vio;
	struct vector3f_s pos_est;
	struct vector3f_s vel_est;
	struct vector3f_s acc;
	struct vector3f_s acc_bias;
};

void pos_est_thread(void *argv);
void pos_est_start(void);
int  pos_est_main(int argc,char *argv[]);

#endif
