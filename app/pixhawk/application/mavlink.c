#include "litos.h"
#include "lsh.h"
#include "mavlink2/common/mavlink.h"
#include "mavlink2/minimal/mavlink_msg_heartbeat.h"
//#include "mavlink2/common/mavlink_bridge_header.h"

void mavlink_receive(int fd, float dt)
{
    int ret;
    int i;
    unsigned char buf[64];
    
    mavlink_message_t msg;
    mavlink_status_t  status;
    
    ret = lt_dev_read(fd,buf,64,0);
    if(ret > 0){
        for(i = 0;i < ret;i++){
            if (mavlink_parse_char(MAVLINK_COMM_0, buf[i], &msg, &status)){
                lsh_printf("mavlink message received\r\n");
            }
        }
    }
}


void mavlink_stream_heartbeat(int fd )
{
    uint16_t len;
    unsigned char buf[256];
    mavlink_message_t msg;
   
    mavlink_msg_heartbeat_pack(5,20,&msg,0, MAV_AUTOPILOT_GENERIC, MAV_MODE_FLAG_SAFETY_ARMED, 0x00, MAV_STATE_STANDBY );
    len = mavlink_msg_to_send_buffer(buf,&msg);
    lt_dev_write(fd,buf,len,0);
}

void mavlink_transmit(int fd, float dt)
{
    mavlink_stream_heartbeat(fd);
}

void mavlink_thread(void *argv)
{
   
    int _uart_fd;
    
    //_uart_fd = lt_dev_open((char *)"ttyS4",O_RDWR | LT_DEVICE_FLAG_INT_TX | LT_DEVICE_FLAG_INT_RX);
    
    while(1){
        mavlink_receive(_uart_fd,0.1f);
        mavlink_transmit(_uart_fd,0.1f);
        lt_msleep(100);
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
