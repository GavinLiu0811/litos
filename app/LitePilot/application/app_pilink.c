#include "litos.h"
#include "lsh.h"
#include "pilink.h"
#include "hrtimer.h"
#include "string.h"
#include "board.h"
#include "serial.h"

struct pilink_instance_s{
    int device;
    struct pilink_handler_s handler;
};

void pilink_instance_init(struct pilink_instance_s *instance,char *name)
{
    instance->device = lt_dev_open(name,O_RDWR | LT_DEVICE_FLAG_DMA_TX | LT_DEVICE_FLAG_DMA_RX);
    
    pilink_handler_init(&instance->handler);
}

void pilink_receive(struct pilink_instance_s *instance)
{
    int ret;
    int i;
    unsigned char buf[128];
    
    ret = lt_dev_read(instance->device,buf,128,0);
    if(ret > 0){
        for(i = 0;i < ret;i++){
            if (pilink_handler_parse(&instance->handler, buf[i]) > 0 ){
                lsh_printf("pilink msg received: sender %d  port %d\r\n",instance->handler.sender,instance->handler.port);
            }
        }
    }
}

int i;

void pilink_transmit(struct pilink_instance_s *instance)
{
    int len;
    volatile uint64_t now = hrtimer_get_us();
    volatile uint64_t eslaped;
    unsigned char buf[24];

    i++;
    
    struct pilink_general_int_s gint;
    gint.module = 10;
    gint.id     = 10;
    gint.value  = i/10;
    
    len = pilink_msg_pack(buf,0x02,0x02,(unsigned char *)&gint,sizeof(gint));
    lt_dev_write(instance->device,buf,len,0);
}



void pilink_thread(void *argv)
{
    struct pilink_instance_s pilink_instance1;
    
    pilink_instance_init(&pilink_instance1,"ttyS3");
    
    while(1){
        pilink_receive(&pilink_instance1);
        pilink_transmit(&pilink_instance1);
        lt_msleep(20);
    }
}

void pilink_start(void)
{
    lt_thread_create(pilink_thread,(char *)"pilink",1024,NULL,16);
}

int pilink_main(int argc,char *argv[])
{ 
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("start pilink on ttyS3\r\n");
        pilink_start();
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}
