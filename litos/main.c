#include "litos.h"
#include "uorb.h"
#include "lsh_cmd.h"
#include "vfs.h"
#include "devfs.h"
#include "hrtimer.h"
#include "board.h"

void cpu_initialize(void);
void board_initialize(void);
void app_start(void);


void init_thread(void *param)
{
    vfs_init();
    vfs_mount("/dev", &g_devfs, NULL);

    board_initialize();
    hrtimer_init();
    orb_init();
    
	lt_thread_create( lt_lsh_main, (const char *) "lsh", 1024, NULL, 15);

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
