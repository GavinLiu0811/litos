#include "litos.h"
#include "lsh.h"
#include "uorb.h"
#include "hrtimer.h"
#include "param.h"
#include "events.h"

void monitor_start(void);
void trigger_start(void);
void photo_taking_start(void);
void sensor_start(void);
void radar_start(void);
void pilink_start(void);


void app_start(void)
{   
    param_init();
    event_init();

    monitor_start();
    trigger_start();
    photo_taking_start();
    sensor_start();
    radar_start();
    pilink_start();
    
    lt_msleep(1000);
    param_load();
}
