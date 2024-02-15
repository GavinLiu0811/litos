#include "litos.h"
#include "lsh_cmd.h"
#include "string.h"
#include "device_types.h"
#include "uorb.h"
#include "board.h"
#include "kserver.h"
#include "stimer.h"
#include "param.h"

bool  run_trigger;
tid_t trigger_tid;

void trigger_thread(void *argv)
{
    int laser_number = 0;
    int trigger_device = -1;

    trigger_device = lt_dev_open("laser trigger",O_RDWR);
    if(trigger_device > -1){
        lsh_printf("laser sensor opened\r\n");
    }else{
        lsh_printf("Can not open device %s\r\n","laser");
    }

    orb_topic_t laser_topic = orb_advertise("laser trigger", sizeof(int));

    while(1){
        if(trigger_device > -1){
            lsh_printf("waiting for triggering\r\n");
            if(lt_dev_ioctl(trigger_device, IO_CMD_USR1, &laser_number) == sizeof(int)){
                lsh_printf("laser sensor published, id is %d\r\n", laser_number);
                orb_publish(laser_topic, &laser_number,sizeof(int));
            }
        }else{
            lt_msleep(100);
        }
    }

    lt_dev_close(trigger_device);
    lt_thread_delete(trigger_tid);
}

void trigger_start(void)
{
    trigger_tid = lt_thread_create(trigger_thread,(char *)"laser app",1024,NULL,16);
}

int trigger_main(int argc,char *argv[])
{ 
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("start photo taking\r\n");
        run_trigger = true;
        trigger_start();
        return 0;
    }

    if(strcmp(argv[1],(char *)"stop") == 0){
        lsh_printf("start photo taking\r\n");
        run_trigger = false;
        return 0;
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}
