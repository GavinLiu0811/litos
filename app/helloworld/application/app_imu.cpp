#include <stdlib.h>
#include <string.h>
#include "device.h"
#include "hal_typedef.h"
#include "litos.h"
#include "lsh.h"
#include "app_imu.h"

class ctest{
    public:
        ctest(){i = 0;}
        
        void set(int x){i = x;}
        int  get(void){return i;}
        void inc(void){i++;}
        
    private:
        int i;
};

void app_imu_thread(void *argv)
{
    int _imu_fd;
    struct imu_fifo_report_s imu_fifo;
    _imu_fd = lt_dev_open((char *)"imu0",O_RDONLY);
    
    ctest t1;
    
    if(_imu_fd < 0){
        lsh_printf("imu0 can not found\r\n");
    }else{
        lsh_printf("imu0 found\r\n");
    }
    
    while(1){
        lt_dev_read(_imu_fd,&imu_fifo,sizeof(imu_fifo),0);
        t1.inc();
        
        lsh_printf("imu:%7.3f %7.3f %7.3f,%d\r\n",
            imu_fifo.reports[0].acc.data[0],imu_fifo.reports[0].acc.data[1],imu_fifo.reports[0].acc.data[2],t1.get());
        lt_msleep(20);
    }
}


int app_imu_main(int argc,char *argv[])
{
    int i;
    char *str = (char *)"abcde";
    
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("starting imu\r\n");
        lt_thread_create(app_imu_thread,(char *)"IMU",512,NULL,10);
    }
    
    for(i = 0; i < 5;i++){
        lsh_printf("0x%02x ",str[i]);
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}


    
    
