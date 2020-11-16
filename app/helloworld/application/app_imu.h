#ifndef _APP_IMU_H_
#define _APP_IMU_H_

struct imu_data_s{
    float acc[3];
    float gyro[3];
    float mag[3];
};

void app_imu_thread_main(void *param);

extern "C" {int app_imu_main(int argc,char *argv[]);}

#endif
