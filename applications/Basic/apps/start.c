#include "litos.h"
#include "led.h"


void app_start(void )
{
    //lt_thread_create( lt_lsh_main, (const char *) "lsh", 1024, NULL, 30);

    led_start();
}