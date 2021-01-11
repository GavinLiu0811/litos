#ifndef _APP_IMU_H_
#define _APP_IMU_H_

#include <stdint.h>

struct imu_data_s{
    float acc[3];
    float gyro[3];
    float temperature;
    uint64_t timestamp;
};

void imu_thread(void *param);
void imu_start(void);
int  imu_main(int argc,char *argv[]);

#endif
