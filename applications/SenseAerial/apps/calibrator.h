#ifndef _CALIBRATOR_H_
#define _CALIBRATOR_H_


#include <stdint.h>

enum calibrating_status_e{
    CALIB_STATUS_UNCAL = 0,
    CALIB_STATUS_DOING,
    CALIB_STATUS_START,
    CALIB_STATUS_CALIBED,
};


struct calibrate_status_s{
    enum calibrating_status_e acc;
    enum calibrating_status_e gyro;
    enum calibrating_status_e mag;
    uint8_t  acc_progress;
    uint8_t  gyro_progress;
    uint8_t  mag_progress;
    uint64_t timestamp;
};

void calibrator_start(void);
int calibrator_main(int argc,char *argv[]);


#endif
