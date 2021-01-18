#ifndef _ATT_EST_H_
#define _ATT_EST_H_

#include <stdint.h>

struct attitude_s{
    float roll;
    float pitch;
    float yaw;
    
    float rollspeed;
    float pitchspeed;
    float yawspeed;
    
    float q[4];
    float dcm[3][3];
    uint64_t timestamp; 
};


void att_est_thread(void *argv);
void att_est_start(void);
int  att_est_main(int argc,char *argv[]);

#endif
