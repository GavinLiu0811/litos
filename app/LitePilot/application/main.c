#include "litos.h"
#include "lsh.h"
#include "uorb.h"
#include "hrtimer.h"
#include "param.h"
#include "imu.h"
#include "gps.h"
#include "pos_est.h"
#include "att_est.h"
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

void application_initialize(void *param)
{
    orb_init();
    
	lt_thread_create( lt_lsh_main, (const char *) "lsh", 512, 
            NULL, 31);
    lt_sleep(1);
    
    param_init();
    event_init();
    
    imu_start();
    mag_start();
    baro_start();
    //gps_start();
    att_est_start();
    //pos_est_start();
    monitor_start();
    pilink_start();
    actuator_start();
    manual_start();
    controller_start();
    system_start();
    flightmode_start();
    calibrator_start();
    
    lt_msleep(1000);
    param_load();
    
	while(1){
		lt_sleep(1000);
	}
}

void components_initialize(void)
{
	lt_dev_init();
	spi_init();
	i2c_init();
}

void board_initialize(void);
// ============================================================================
int main( void ) 
{
    components_initialize();
    board_initialize();
    
    hrtimer_init();
	
    // threads get started here...
    lt_thread_create( application_initialize, (const char *) "init", 128, 
            NULL, 50);

    lt_os_start(); // This should never return.

    // Will only get here if there was insufficient memory to create
    // the idle thread.
    for( ;; );  
}


