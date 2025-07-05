#include "litos.h"
#include "uorb.h"

void cpu_initialize(void);
void board_initialize(void);
void app_start(void);

void init_thread(void *param)
{
    board_initialize();
    //hrtimer_init();
    orb_init();

	lt_sleep(1);

	app_start();
    
	while(1){
		lt_sleep(100);
	}
}

int main( void ) 
{
    cpu_initialize();

    lt_thread_create( init_thread, (const char *) "init", 512, NULL, 31);

    lt_os_start(); 

    for( ;; );  
}
