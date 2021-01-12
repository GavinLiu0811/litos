#include "litos.h"
#include "lsh.h"
#include "mavlink2/common/mavlink.h"

struct 

void mavlink_thread(void *argv)
{
    int ret;
    int i;
    unsigned char buf[64];
    int _uart_fd;
    
    mavlink_message_t msg;
    mavlink_status_t  status;
    
    _uart_fd = lt_dev_open((char *)"ttyS1",O_RDWR);
    
    while(1){
        ret = lt_dev_read(_uart_fd,buf,64,0);
        if(ret > 0){
            for(i = 0;i < ret;i++){
                if (mavlink_parse_char(MAVLINK_COMM_0, buf[i], &msg, &status)){
                    lsh_printf("mavlink message received\r\n");
                }
            }
        }
        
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
