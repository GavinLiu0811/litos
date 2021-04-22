#include "litos.h"
#include "lsh.h"
#include "pilink.h"
#include "hrtimer.h"
#include "string.h"
#include "board.h"
#include "serial.h"
#include "att_est.h"
#include "uorb.h"

struct pilink_instance_s{
    int device;
    struct pilink_handler_s handler;
    
    orb_id_t att_id;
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
    
    unsigned char name[20];
    
    struct attitude_s   att;

    i++;
    
    struct pilink_general_float_s gint;
    
    if(instance->att_id == NULL){
        instance->att_id = orb_subscribe("att");
    }else{
        orb_copy(instance->att_id,&att,sizeof(att),0);
    }
    
    if(i % 200 == 0){
        memcpy(name,"   ROLL",7);
        name[0] = 0x02;
        name[1] = 10;
        name[2] = 10;
        
        len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_PORT_ID_COMMAND,name,7);
        lt_dev_write(instance->device,buf,len,0);
        lt_msleep(1);
        
        memcpy(name,"   PITCH",8);
        name[0] = 0x02;
        name[1] = 10;
        name[2] = 11;
        len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_PORT_ID_COMMAND,name,8);
        lt_dev_write(instance->device,buf,len,0);
        lt_msleep(1);
        
        memcpy(name,"   YAW",6);
        name[0] = 0x02;
        name[1] = 10;
        name[2] = 12;
        len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_PORT_ID_COMMAND,name,6);
        lt_dev_write(instance->device,buf,len,0);
        lt_msleep(1);
        
        memcpy(name,"   RATEX",8);
        name[0] = 0x02;
        name[1] = 10;
        name[2] = 13;
        len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_PORT_ID_COMMAND,name,8);
        lt_dev_write(instance->device,buf,len,0);
        lt_msleep(1);
        
        memcpy(name,"   RATEY",8);
        name[0] = 0x02;
        name[1] = 10;
        name[2] = 14;
        len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_PORT_ID_COMMAND,name,8);
        lt_dev_write(instance->device,buf,len,0);
        lt_msleep(1);
        
        memcpy(name,"   RATEZ",8);
        name[0] = 0x02;
        name[1] = 10;
        name[2] = 15;
        len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_PORT_ID_COMMAND,name,8);
        lt_dev_write(instance->device,buf,len,0);
        lt_msleep(1);

    }
    
    gint.module = 10;
    gint.id     = 10;
    gint.value  = att.eulur.roll * 57.3f;
    len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_PORT_ID_FLOAT_DATA,(unsigned char *)&gint,sizeof(gint));
    lt_dev_write(instance->device,buf,len,0);
    
    gint.module = 10;
    gint.id     = 11;
    gint.value  = att.eulur.pitch * 57.3f;
    len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_PORT_ID_FLOAT_DATA,(unsigned char *)&gint,sizeof(gint));
    lt_dev_write(instance->device,buf,len,0);
    
    gint.module = 10;
    gint.id     = 12;
    gint.value  = att.eulur.yaw * 57.3f;
    len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_PORT_ID_FLOAT_DATA,(unsigned char *)&gint,sizeof(gint));
    lt_dev_write(instance->device,buf,len,0);
    
    gint.module = 10;
    gint.id     = 13;
    gint.value  = att.rate.data[0] * 57.3f;
    len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_PORT_ID_FLOAT_DATA,(unsigned char *)&gint,sizeof(gint));
    lt_dev_write(instance->device,buf,len,0);
    
    gint.module = 10;
    gint.id     = 14;
    gint.value  = att.rate.data[1] * 57.3f;
    len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_PORT_ID_FLOAT_DATA,(unsigned char *)&gint,sizeof(gint));
    lt_dev_write(instance->device,buf,len,0);
    
    gint.module = 10;
    gint.id     = 15;
    gint.value  = att.rate.data[2] * 57.3f;
    len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_PORT_ID_FLOAT_DATA,(unsigned char *)&gint,sizeof(gint));
    lt_dev_write(instance->device,buf,len,0);
}



void pilink_thread(void *argv)
{
    struct pilink_instance_s pilink_instance1;
    
    pilink_instance_init(&pilink_instance1,"ttyS3");
    pilink_instance1.att_id = NULL;
    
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
