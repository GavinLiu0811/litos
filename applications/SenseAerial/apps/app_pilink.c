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
#include "app_pilink.h"


struct pilink_instance_s{
    int device;
    struct pilink_handler_s handler;
    struct pilink_stream_s  *streams[PILINK_STREAMS_MAX];
};

static orb_topic_t vio_topic;
static orb_topic_t ex_pos_sp_topic;
static orb_topic_t ex_sensor_imu_topic;
static orb_topic_t pilink_commmand_topic;


static void pilink_instance_init(struct pilink_instance_s *instance,char *name)
{
    instance->device = vfs_open(name,O_RDWR);
    if(instance->device > -1){
        struct lt_serial_cfg_s cfg;

        cfg.buad_rate = 230400;
        cfg.data_bits = DATA_BITS_8;
        cfg.parity = PARITY_NONE;
        cfg.stop_bits = STOP_BITS_1;

        (void)vfs_ioctl(instance->device, LT_DEVICE_CTRL_CONFIG, &cfg);
        (void)vfs_ioctl(instance->device, LT_DEVICE_CTRL_FIFOFLUSH, NULL);
    }else{
        lsh_printf("[PILINK] Can not open device %s\r\n",name);
    }
    
    pilink_handler_init(&instance->handler);

    for(int i = 0; i < PILINK_STREAMS_MAX; i++){
        instance->streams[i] = NULL;
    }
}


static void pilink_instance_add_stream(struct pilink_instance_s *instance, const char *name)
{
    int i;
    struct pilink_stream_s  *stream;
    
    stream = NULL;
    
    if(instance != NULL){
    for(i = 0; i < PILINK_STREAMS_MAX; i++){  // cppcheck-suppress misra-c2012-15.4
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
}


static void pilink_receive(struct pilink_instance_s *instance)
{
    int ret;
    int i;
    unsigned char buf[512];
    unsigned char *ptr;
    int parse_result;
    
    ret = vfs_read(instance->device,buf,512);
    if(ret > 0){
        for(i = 0;i < ret;i++){
            parse_result = pilink_handler_parse(&instance->handler, buf[i]);
            if (parse_result > 0 ){
                ptr = pilink_handler_get_data(&(instance->handler));

                if(instance->handler.type == PILINK_TYPE_PILOT_VIO){  // cppcheck-suppress misra-c2012-10.4
                    // cppcheck-suppress misra-c2012-11.3
                    struct pilink_pilot_vio_s *vio = (struct pilink_pilot_vio_s *)ptr;       
                    (void)orb_publish(vio_topic, vio, sizeof(struct pilink_pilot_vio_s));
                }

                if(instance->handler.type == PILINK_TYPE_PILOT_SETPOINT){  // cppcheck-suppress misra-c2012-10.4
                    // cppcheck-suppress misra-c2012-11.3
                    struct pilink_pilot_setpoint_s *ex_pos_sp = (struct pilink_pilot_setpoint_s *)ptr;  
                    ex_pos_sp->timestamp = hrtimer_get_us();   
                    (void)orb_publish(ex_pos_sp_topic, ex_pos_sp, sizeof(struct pilink_pilot_setpoint_s));
                }

                if(instance->handler.type == PILINK_TYPE_PILOT_COMMAND){  // cppcheck-suppress misra-c2012-10.4
                    // cppcheck-suppress misra-c2012-11.3
                    struct pilink_pilot_command_s *cmd = (struct pilink_pilot_command_s *)ptr;
                    (void)orb_publish(pilink_commmand_topic, cmd, sizeof(struct pilink_pilot_command_s));
                }

				if(instance->handler.type == PILINK_TYPE_PILOT_IMU){  // cppcheck-suppress misra-c2012-10.4
                    // cppcheck-suppress misra-c2012-11.3
                    struct pilink_pilot_imu_s *imu = (struct pilink_pilot_imu_s *)ptr;
                    (void)orb_publish(ex_sensor_imu_topic, imu, sizeof(struct pilink_pilot_imu_s));
                }
            }else if(parse_result < 0){
                lsh_printf("parse error:%d\r\n",parse_result);
            }else{
                /* nothing */
            }
        }
    }
}


static void pilink_transmit(struct pilink_instance_s *instance)
{
    int i;
    volatile uint64_t now = hrtimer_get_us();
    uint64_t eslaped;
    uint64_t threshold;
    
    for(i = 0;i < PILINK_STREAMS_MAX;i++){
        if(instance->streams[i] != NULL){
            if((instance->streams[i]->send != NULL) && (instance->streams[i]->interval_ms > 0ULL)){
                eslaped = now - instance->streams[i]->timestamp_last;
                threshold = instance->streams[i]->interval_ms * 1000ULL;
                if((eslaped) > (threshold)){
                    instance->streams[i]->send(instance->device, instance->streams[i]);
                    instance->streams[i]->timestamp_last = now;
                }
            }
        }
    }
}


static struct pilink_instance_s pilink_instance1;
static struct pilink_string_s   pilink_msg_buf;  // cppcheck-suppress misra-c2012-8.9

/* cppcheck-suppress misra-c2012-8.7 */
int pilink_put_message(char *str,int len)
{
    int8_t buf[160];
    unsigned int length;
    const int copy_len = (len > 128) ? 128 : len;

    (void)memcpy(pilink_msg_buf.msg,str,copy_len);
    pilink_msg_buf.timestamp = hrtimer_get_us();
    pilink_msg_buf.len = (unsigned char)copy_len;

    length = pilink_msg_pack(buf,PILINK_BOARD_ID, PILINK_TYPE_STRING,(unsigned char *)&pilink_msg_buf, sizeof(struct pilink_string_s));
    return vfs_write(pilink_instance1.device,buf,length);
}

void pilink_thread(void *argv)
{
    (void)argv;
    lt_sleep(2);
    char pilink_device_name[] = PILINK_DEVICE;  // cppcheck-suppress misra-c2012-7.4
    pilink_instance_init(&pilink_instance1,pilink_device_name);

    char vio_name[] = "VIO";  // cppcheck-suppress misra-c2012-7.4
    vio_topic             = orb_advertise(vio_name,sizeof(struct pilink_pilot_vio_s));
    char ex_pos_sp_name[] = "EX_POS_SP";  // cppcheck-suppress misra-c2012-7.4
    ex_pos_sp_topic       = orb_advertise(ex_pos_sp_name,sizeof(struct pilink_pilot_setpoint_s));
    char pi_cmd_name[] = "PI_CMD";  // cppcheck-suppress misra-c2012-7.4
    pilink_commmand_topic = orb_advertise(pi_cmd_name,sizeof(struct pilink_pilot_command_s));
    char ex_imu_name[] = "EX_IMU";  // cppcheck-suppress misra-c2012-7.4
	ex_sensor_imu_topic   = orb_advertise(ex_imu_name,sizeof(struct pilink_pilot_imu_s));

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

void pilink_start(void)
{
    (void)lt_thread_create(pilink_thread,(char *)"pilink",1024,NULL,16);  // cppcheck-suppress misra-c2012-11.8  // cppcheck-suppress misra-c2012-7.4
}

/* cppcheck-suppress misra-c2012-8.7 */
int pilink_main(int argc,char *argv[])
{ 
    (void)argc;
    if(strcmp(argv[1],(char *)"start") == 0){  // cppcheck-suppress misra-c2012-11.8  // cppcheck-suppress misra-c2012-7.4
        lsh_printf("start pilink on ttyS3\r\n");
        pilink_start();
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}
