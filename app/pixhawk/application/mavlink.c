#include "litos.h"
#include "lsh.h"
#include "mavlink2/common/mavlink.h"
#include "mavlink2/minimal/mavlink_msg_heartbeat.h"
#include "mavlink2/common/mavlink_msg_ping.h"
#include "mavlink2/common/mavlink_msg_highres_imu.h"
#include "hrtimer.h"


#define SYSTEM_ID    1
#define COMPONENT_ID 1

uint32_t mavlink_sequence = 0;

//#include "mavlink2/common/mavlink_bridge_header.h"

struct mavlink_stream_s{
    uint64_t timestamp_last;
    uint64_t interval_ms;
    void     (*stream_tx)(int id);
    
};

int mavlink_stream_send_msg(int fd,mavlink_message_t *msg)
{
    int len;
    unsigned char buf[256];
    
    len = mavlink_msg_to_send_buffer(buf,msg);
    return lt_dev_write(fd,buf,len,0);
}


void mavlink_stream_heartbeat(int fd )
{
    mavlink_message_t msg;
   
    mavlink_msg_heartbeat_pack(SYSTEM_ID,COMPONENT_ID,&msg,0, MAV_AUTOPILOT_PX4, 0x41, 0x00010000, 0x00 );
    mavlink_stream_send_msg(fd,&msg);
}

void mavlink_stream_ping(int fd )
{
    mavlink_message_t msg;
        
    mavlink_msg_ping_pack( SYSTEM_ID,COMPONENT_ID,&msg,hrtimer_get_us(),mavlink_sequence,0,0);
    mavlink_stream_send_msg(fd,&msg);
}

void mavlink_stream_highres_imu( int fd )
{
    mavlink_message_t msg;
        
    mavlink_msg_highres_imu_pack(SYSTEM_ID,COMPONENT_ID,&msg,hrtimer_get_us(),
                                                    0.1f,-0.2f,-9.7f,\
                                                    0.0011f,-0.0024f,0.005f,\
                                                    300.f,50.f,-20.f,\
                                                    0,0,0,0,0x1fff,0);

    mavlink_stream_send_msg(fd,&msg);
}



struct mavlink_stream_s mavlink_stream_list[] = {
    {0,1000,mavlink_stream_heartbeat},
    {0,5000,mavlink_stream_ping},
    {0,10,mavlink_stream_highres_imu},
};

void mavlink_receiver_handle_ping(int fd, mavlink_message_t *msg)
{
    mavlink_ping_t ping;
    mavlink_msg_ping_decode( msg, &ping );
    mavlink_message_t msg_send;
    
    // This is a ping request. Return it to the system which requested the ping.
    if ( ( ping.target_system == 0 ) && ( ping.target_component == 0 ) )
    {
        mavlink_msg_ping_pack(SYSTEM_ID, COMPONENT_ID,&msg_send,ping.time_usec,ping.seq,msg->sysid,msg->compid);
        mavlink_stream_send_msg(fd,&msg_send);
    }
    
    // This is a returned ping message from this system. Calculate latency from it.
    else if ( ( ping.target_system == SYSTEM_ID ) &&
              ( ping.target_component == COMPONENT_ID ) )
    {
    }
}

void mavlink_receive(int fd)
{
    int ret;
    int i;
    unsigned char buf[128];
    
    mavlink_message_t msg;
    mavlink_status_t  status;
    
    ret = lt_dev_read(fd,buf,128,0);
    if(ret > 0){
        for(i = 0;i < ret;i++){
            if (mavlink_parse_char(MAVLINK_COMM_0, buf[i], &msg, &status)){
                lsh_printf("mavlink message received. %d\r\n",msg.msgid);
                
                if(msg.msgid == MAVLINK_MSG_ID_PING){
                    lsh_printf("ping\r\n");
                    mavlink_receiver_handle_ping(fd,&msg);
                }
            }
        }
    }
}




void mavlink_transmit(int fd)
{
    int i;
    volatile uint64_t now = hrtimer_get_us();
    volatile uint64_t eslaped;
    
    for(i = 0;i < (sizeof(mavlink_stream_list) / sizeof(mavlink_stream_list[0]));i++){
        if((mavlink_stream_list[i].stream_tx != NULL) && (mavlink_stream_list[i].interval_ms > 0)){
            eslaped = now - mavlink_stream_list[i].timestamp_last;
            if(eslaped > mavlink_stream_list[i].interval_ms * 1000){
                mavlink_stream_list[i].stream_tx(fd);
                mavlink_stream_list[i].timestamp_last = now;
            }
        }
    }
}

void mavlink_thread(void *argv)
{
    int _uart_fd;
    
    _uart_fd = lt_dev_open((char *)"ttyS4",O_RDWR | LT_DEVICE_FLAG_INT_TX | LT_DEVICE_FLAG_INT_RX);
    
    while(1){
        mavlink_receive(_uart_fd);
        mavlink_transmit(_uart_fd);
        lt_msleep(5);
    }
}

void mavlink_start(void)
{
    lt_thread_create(mavlink_thread,(char *)"mavlink",512,NULL,10);
}

int mavlink_main(int argc,char *argv[])
{ 
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("start mavlink on ttyS3\r\n");
        mavlink_start();
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}
