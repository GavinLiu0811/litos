#ifndef _ATT_EST_H_
#define _ATT_EST_H_

#include <stdint.h>
#include "vector.h"
#include "quaternion.h"

struct attitude_s{
    struct vector3f_s eulur;
    struct quaternion_s q;
    struct vector3f_s rate;

    float dcm[3][3];
    uint64_t timestamp; 
};


void att_est_thread(void *argv);
void att_est_start(void);
int  att_est_main(int argc,char *argv[]);

#endif
