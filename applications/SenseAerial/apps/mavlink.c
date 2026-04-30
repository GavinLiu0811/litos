#include "litos.h"
#include "lsh.h"
#include "mavlink2/common/mavlink.h"
#include "mavlink_stream.h"
#include "hrtimer.h"
#include "string.h"
#include "board.h"
#include "serial.h"

struct mavlink_instance_s{
    struct mavlink_channel_s channel;
    struct mavlink_stream_s  *streams[MAVLINK_STREAMS_MAX];
};

static void mavlink_instance_init(struct mavlink_instance_s *instance, const char *port, int chan);
static void mavlink_instance_add_stream(struct mavlink_instance_s *instance, const char *name);
static void mavlink_receiver_handle_ping(int fd, mavlink_message_t *msg);
static void mavlink_receive(struct mavlink_instance_s *instance);
static void mavlink_transmit(struct mavlink_instance_s *instance);
static void mavlink_thread(void *argv);

static void mavlink_instance_init(struct mavlink_instance_s *instance, const char *port, int chan)
{
    struct lt_serial_cfg_s cfg = serial_default_cfg;
    
    if(instance == NULL){
        return;
    }
    
    if((chan < MAVLINK_COMM_0) || (chan > MAVLINK_COMM_3)){
        return;
    }
    
    (void)memset(instance,0x00,sizeof(struct mavlink_instance_s));
    instance->channel.fd = vfs_open(port,O_RDWR);
    
    if(instance->channel.fd < 0){
        lsh_printf("[mavlink]Can't open port %s \r\n",port);
    }else{
        lsh_printf("[mavlink]Start mavlink on port %s \r\n",port);
        cfg.buad_rate = 115200;
        (void)vfs_ioctl(instance->channel.fd,LT_DEVICE_CTRL_CONFIG,&cfg);
        
        instance->channel.chan = chan;
    }
    
}

static void mavlink_instance_add_stream(struct mavlink_instance_s *instance, const char *name)
{
    int i;
    struct mavlink_stream_s  *stream;
    
    if(instance == NULL){
        return;
    }
    
    stream = NULL;
    for(i = 0; i < MAVLINK_STREAMS_MAX; i++){
        if(global_mavlink_streams[i] != NULL){
            
            /* need consider overflow */
            if(strcmp(name,global_mavlink_streams[i]->name) == 0){
                stream = global_mavlink_streams[i];
                break;
            }
        }else{
            break;
        }
    }
    
    if(stream != NULL){
        for(i = 0; i < MAVLINK_STREAMS_MAX; i++){
            if(instance->streams[i] == NULL){
                instance->streams[i] = stream;
                break;
            }
        }
    }
}



static void mavlink_receiver_handle_ping(int fd, mavlink_message_t *msg)
{
    mavlink_ping_t ping;
    mavlink_msg_ping_decode(msg, &ping);
    mavlink_message_t msg_send;
    
    /* This is a ping request. Return it to the system which requested the ping. */
    if((ping.target_system == 0) && (ping.target_component == 0))
    {
        (void)mavlink_msg_ping_pack(SYSTEM_ID, COMPONENT_ID, &msg_send, 
                                    ping.time_usec, ping.seq, msg->sysid, msg->compid);
        (void)mavlink_stream_send_msg(fd, &msg_send);
    }
    
    /* This is a returned ping message from this system. Calculate latency from it. */
    else if((ping.target_system == SYSTEM_ID) &&
            (ping.target_component == COMPONENT_ID))
    {
        /* Intentionally empty - ping response received */
    }
}

static void mavlink_receive(struct mavlink_instance_s *instance)
{
    int ret;
    int i;
    unsigned char buf[128];
    
    mavlink_message_t msg;
    mavlink_status_t  status;
    
    ret = vfs_read(instance->channel.fd,buf,128);
    if(ret > 0){
        for(i = 0;i < ret;i++){
            if (mavlink_parse_char(instance->channel.chan, buf[i], &msg, &status)){
                if(msg.msgid == MAVLINK_MSG_ID_PING){
                    lsh_printf("ping\r\n");
                    mavlink_receiver_handle_ping(instance->channel.fd,&msg);
                }
            }
        }
    }
}

static void mavlink_transmit(struct mavlink_instance_s *instance)
{
    int i;
    uint64_t now = hrtimer_get_us();
    uint64_t eslaped;
    
    for(i = 0;i < MAVLINK_STREAMS_MAX;i++){
        if(instance->streams[i] != NULL){
            if((instance->streams[i]->send != NULL) && (instance->streams[i]->interval_ms > 0)){
                eslaped = now - instance->streams[i]->timestamp_last;
                if(eslaped > (uint64_t)(instance->streams[i]->interval_ms * 1000)){
                    instance->streams[i]->send(&instance->channel,instance->streams[i]);
                    instance->streams[i]->timestamp_last = now;
                }
            }
        }
    }
}


static struct mavlink_instance_s mavlink_instance1;

static void mavlink_thread(void *argv)
{
    char heartbeat_name[]   = "HEARTBEAT";
    char highres_name[]     = "HIGHRES IMU";
    char ping_name[]        = "PING";
    char attitude_name[]    = "ATTITUDE";
    char manual_name[]      = "MANUAL";
    char setpoint_name[]    = "SETPOINT";
    char local_pos_name[]   = "LOCAL_POSITION_NED";
    char altitude_name[]    = "ALTITUDE";
    
    (void)argv;
    
    {
        char device_name[] = MAVLINK_DEVICE;
        mavlink_instance_init(&mavlink_instance1, device_name, MAVLINK_COMM_0);
    }
    
    mavlink_instance_add_stream(&mavlink_instance1,heartbeat_name);
    mavlink_instance_add_stream(&mavlink_instance1,highres_name);
    mavlink_instance_add_stream(&mavlink_instance1,ping_name);
    mavlink_instance_add_stream(&mavlink_instance1,attitude_name);
    mavlink_instance_add_stream(&mavlink_instance1,manual_name);
    mavlink_instance_add_stream(&mavlink_instance1,setpoint_name);
    mavlink_instance_add_stream(&mavlink_instance1,local_pos_name);
    mavlink_instance_add_stream(&mavlink_instance1,altitude_name);
    
    while(1){
        mavlink_receive(&mavlink_instance1);
        mavlink_transmit(&mavlink_instance1);
        lt_msleep(10);
    }
}

void mavlink_start(void)
{
    lt_thread_create(mavlink_thread,"mavlink",1024,NULL,16);
}

int mavlink_main(int argc,char *argv[])
{
    (void)argc;
    
    if(strcmp(argv[1],"start") == 0){
        lsh_printf("start mavlink on ttyS3\r\n");
        mavlink_start();
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}
