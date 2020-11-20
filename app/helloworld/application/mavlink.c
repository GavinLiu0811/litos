#include "litos.h"
#include "lsh.h"
#include "mavlink2/common/mavlink.h"

void mavlink_thread(void *argv)
{
    unsigned char buf[64];
    int _uart_fd;
    
    _uart_fd = lt_dev_open((char *)"ttyS3",O_RDWR);
    
    while(1){
        
        if(lt_dev_read(_uart_fd,buf,64,0) > 0){
            lsh_printf("data received\r\n");
        }
        
        lt_msleep(100);
        
    }
}

int mavlink_main(int argc,char *argv[])
{ 
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("start mavlink on ttyS3\r\n");
        lt_thread_create(mavlink_thread,(char *)"mavlink",512,NULL,10);
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}
