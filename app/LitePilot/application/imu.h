#ifndef _APP_IMU_H_
#define _APP_IMU_H_

#include <stdint.h>
#include "vector.h"

struct imu_data_s{
    struct vector3f_s acc;
    struct vector3f_s gyro;
    float temperature;
    uint64_t timestamp;
};

void imu_thread(void *param);
void imu_start(void);
int  imu_main(int argc,char *argv[]);

#endif
