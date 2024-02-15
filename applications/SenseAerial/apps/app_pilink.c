#include "litos.h"
#include "lsh_cmd.h"
#include "pilink_core.h"
#include "pilink_pilot.h"
#include "hrtimer.h"
#include "string.h"
#include "board.h"
#include "serial.h"
#include "attitude_estimator.h"
#include "uorb.h"
#include "board.h"
#include <stdarg.h>
#include "pilink_stream.h"
#include "kserver.h"

int  pilink_log_and_print(const char* fmt, ...);

struct pilink_instance_s{
    int device;
    struct pilink_handler_s handler;
    struct pilink_stream_s  *streams[PILINK_STREAMS_MAX];
};

orb_topic_t vio_topic;
orb_topic_t ex_pos_sp_topic;
orb_topic_t ex_sensor_imu_topic;
orb_topic_t pilink_commmand_topic;


void pilink_instance_init(struct pilink_instance_s *instance,char *name)
{
    instance->device = lt_dev_open(name,O_RDWR | LT_DEVICE_FLAG_DMA_TX | LT_DEVICE_FLAG_DMA_RX);
    if(instance->device > -1){
        struct lt_serial_cfg_s cfg;

        cfg.buad_rate = 230400;
        cfg.data_bits = DATA_BITS_8;
        cfg.parity = PARITY_NONE;
        cfg.stop_bits = STOP_BITS_1;

        lt_dev_ioctl(instance->device, LT_DEVICE_CTRL_CONFIG, &cfg);
        lt_dev_ioctl(instance->device, LT_DEVICE_CTRL_FIFOFLUSH, NULL);
    }else{
        lsh_printf("[PILINK] Can not open device %s\r\n",name);
    }
    
    pilink_handler_init(&instance->handler);

    for(int i = 0; i < PILINK_STREAMS_MAX; i++){
        instance->streams[i] = NULL;
    }
}


void pilink_instance_add_stream(struct pilink_instance_s *instance, char *name)
{
    int i;
    struct pilink_stream_s  *stream;
    
    if(instance == NULL){
        return;
    }
    
    stream = NULL;
    for(i = 0; i < PILINK_STREAMS_MAX; i++){
        if(global_pilink_streams[i] != NULL){
            
            /* need consider overflow */
            if(strcmp(name,global_pilink_streams[i]->name) == 0){
                stream = (struct pilink_stream_s *)global_pilink_streams[i];
                break;
            }
        }else{
            break;
        }
    }
    
    if(stream != NULL){
        for(i = 0; i < PILINK_STREAMS_MAX; i++){
            if(instance->streams[i] == NULL){
                instance->streams[i] = stream;
                lsh_printf("[PILINK]stream %s added\r\n",name);
                break;
            }
        }
    }else{
        lsh_printf("[PILINK]can not find stream %s\r\n",name);
    }
}


void pilink_receive(struct pilink_instance_s *instance)
{
    int ret;
    int i;
    unsigned char buf[512];
    unsigned char *ptr;
    int parse_result;
    
    ret = lt_dev_read(instance->device,buf,512,0);
    if(ret > 0){
        for(i = 0;i < ret;i++){
            parse_result = pilink_handler_parse(&instance->handler, buf[i]);
            if (parse_result > 0 ){
                ptr = pilink_handler_get_data(&(instance->handler));

                if(instance->handler.type == PILINK_TYPE_PILOT_VIO){
                    struct pilink_pilot_vio_s *vio = (struct pilink_pilot_vio_s *)ptr;       
                    orb_publish(vio_topic, vio, sizeof(struct pilink_pilot_vio_s));
                }

                if(instance->handler.type == PILINK_TYPE_PILOT_SETPOINT){
                    struct pilink_pilot_setpoint_s *ex_pos_sp = (struct pilink_pilot_setpoint_s *)ptr;  
                    ex_pos_sp->timestamp = hrtimer_get_us();   
                    orb_publish(ex_pos_sp_topic, ex_pos_sp, sizeof(struct pilink_pilot_setpoint_s));
                }

                if(instance->handler.type == PILINK_TYPE_PILOT_COMMAND){
                    struct pilink_pilot_command_s *cmd = (struct pilink_pilot_command_s *)ptr;
                    orb_publish(pilink_commmand_topic, cmd, sizeof(struct pilink_pilot_command_s));
                }

				if(instance->handler.type == PILINK_TYPE_PILOT_IMU){
                    struct pilink_pilot_imu_s *imu = (struct pilink_pilot_imu_s *)ptr;
                    orb_publish(ex_sensor_imu_topic, imu, sizeof(struct pilink_pilot_imu_s));
                }
            }else if(parse_result < 0){
                lsh_printf("parse error:%d\r\n",parse_result);
            }
        }
    }
}


void pilink_transmit(struct pilink_instance_s *instance)
{
    int i;
    volatile uint64_t now = hrtimer_get_us();
    volatile uint64_t eslaped;
    
    for(i = 0;i < PILINK_STREAMS_MAX;i++){
        if(instance->streams[i] != NULL){
            if((instance->streams[i]->send != NULL) && (instance->streams[i]->interval_ms > 0)){
                eslaped = now - instance->streams[i]->timestamp_last;
                if(eslaped > instance->streams[i]->interval_ms * 1000){
                    instance->streams[i]->send(instance->device, instance->streams[i]);
                    instance->streams[i]->timestamp_last = now;
                }
            }
        }
    }
}


struct pilink_instance_s pilink_instance1;
struct pilink_string_s   pilink_msg_buf;

int pilink_put_message(char *str,int len)
{
    int8_t buf[160];
    unsigned int length;

    if(len > 128){
        len = 128;
    }

    memcpy(pilink_msg_buf.msg,str,len);
    pilink_msg_buf.timestamp = hrtimer_get_us();
    pilink_msg_buf.len = (unsigned char)len;

    length = pilink_msg_pack(buf,PILINK_BOARD_ID, PILINK_TYPE_STRING,(unsigned char *)&pilink_msg_buf, sizeof(struct pilink_string_s));
    return lt_dev_write(pilink_instance1.device,buf,length,0);
}

void pilink_thread(void *argv)
{
    lt_sleep(2);
    pilink_instance_init(&pilink_instance1,PILINK_DEVICE);

    vio_topic             = orb_advertise("VIO",sizeof(struct pilink_pilot_vio_s));
    ex_pos_sp_topic       = orb_advertise("EX_POS_SP",sizeof(struct pilink_pilot_setpoint_s));
    pilink_commmand_topic = orb_advertise("PI_CMD",sizeof(struct pilink_pilot_command_s));
	ex_sensor_imu_topic   = orb_advertise("EX_IMU",sizeof(struct pilink_pilot_imu_s));

    pilink_instance_add_stream(&pilink_instance1, "HEARTBEAT");
    //pilink_instance_add_stream(&pilink_instance1, "MANUAL");
    pilink_instance_add_stream(&pilink_instance1, "IMU");
    //pilink_instance_add_stream(&pilink_instance1, "BARO");
    pilink_instance_add_stream(&pilink_instance1, "ATT");
    pilink_instance_add_stream(&pilink_instance1, "LOCALPOS");
    //pilink_instance_add_stream(&pilink_sinstance1, "SETPOINT");
	//pilink_instance_add_stream(&pilink_instance1, "POS_EST");
	//pilink_instance_add_stream(&pilink_instance1, "ACTUATOR");
    
    while(1){
        pilink_receive(&pilink_instance1);
        pilink_transmit(&pilink_instance1);
        lt_msleep(2);
    }
}

int  pilink_log(const char* fmt, ...)
{
    unsigned int length;
    int8_t buf[256];
    va_list ap;

    va_start(ap, fmt);
    length = lt_vsprintf(buf, fmt, ap);
    va_end(ap);

    pilink_put_message(buf,length);
}

int  pilink_log_and_print(const char* fmt, ...)
{
    unsigned int length;
    int8_t buf[256];
    va_list ap;

    va_start(ap, fmt);
    length = lt_vsprintf(buf, fmt, ap);
    va_end(ap);

    pilink_put_message(buf,length);
    lsh_puts(buf,length);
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
