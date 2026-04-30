#include "litos.h"
#include "hrtimer.h"
#include "param.h"
#include "imu.h"
#include "gps.h"
#include "position_estimator.h"
#include "attitude_estimator.h"
#include "system.h"
#include "calibrator.h"
#include "events.h"
#include "flightmode_manager.h"
#include "app_pilink.h"

void mag_start(void);
void baro_start(void);
void mavlink_start(void);
void monitor_start(void);
void actuator_start(void);
void manual_start(void);
void controller_start(void);
void pilink_start(void);
void app_start(void);

void app_start(void )  // cppcheck-suppress misra-c2012-8.7
{
    (void)lt_thread_create( lt_lsh_main, (const char *) "lsh", 1024, NULL, 30);
    lt_msleep(200);
    pilink_start();
    lt_msleep(200);
    
    param_init();
    event_init();
    
    imu_start();
    mag_start();
    baro_start();
    gps_start();
    att_est_start();
    pos_est_start();
    monitor_start();
    
    actuator_start();
    manual_start();
    controller_start();
    system_start();
    flightmode_start();
    calibrator_start(); 

    lt_msleep(1000);
    (void)param_load();
}