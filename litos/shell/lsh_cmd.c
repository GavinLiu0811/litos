/*
 * @file          lsh_cmd.c
 * @author        Gavin Liu
 * @version       v0.2
 *
 * Change Logs:
 * Date           Author       Notes
 * 2015-09-09     Gavin Liu    the first version
 * 2015-09-10     Gavin Liu    add tab auto complete function
 */

#include "lsh_cmd.h"
#include "board.h"
#include "stdarg.h"
#include "stdio.h"

#if LSH_ENABLE

int lsh_help(int argc,char* argv[])
{
    syscall *index;
    lsh_printf("LSH V0.3\r\n");
    lsh_printf("A lightweight shell!\r\n"); 
    
    lsh_printf("\r\nbuiltin commands:\r\n");
    for(index = cmd_list_begin;index < cmd_list_end;index++)
        lsh_printf("%s\r\n",index->name);
    
    return 0;
}

int lsh_hello(int argc,char* argv[])
{
    lsh_printf("\r\nhello lsh!\r\n\r\n");
    return 0;
} 


#include "task.h"

int list_thread(int argc,char *argv[])
{
    int i;
    int task_num;
    
    int memory_lost;
    
    TaskStatus_t *task_status_array;
    uint32_t      total_run_time;
    uint32_t      StatusArraySize;
    
    char *status_string[eInvalid+1];
    
    status_string[eRunning]   = "Runing";
    status_string[eReady]     = "Ready";
    status_string[eBlocked]   = "Blocked";
    status_string[eSuspended] = "Suspended";
    status_string[eDeleted]   = "Deleted";
    status_string[eInvalid]   = "Invalid";
    
    task_num = uxTaskGetNumberOfTasks();
    
    StatusArraySize = task_num * sizeof( TaskStatus_t );

	task_status_array = (TaskStatus_t *)pvPortMalloc( StatusArraySize );
    
    if(task_status_array != NULL){
        task_num = uxTaskGetSystemState(task_status_array,task_num,&total_run_time);
        memory_lost = xPortGetFreeHeapSize();
        
        lsh_printf("--------------------------------------------------------------------------\r\n");
        lsh_printf("system info: boot time: %5ds memory: %6d byte used, %6d bytes free\r\n",total_run_time / 1000000,\
                        configTOTAL_HEAP_SIZE - memory_lost,memory_lost);
        lsh_printf("--------------------------------------------------------------------------\r\n");
        lsh_printf(" id name                priority   state        stack remain    cpu usage \r\n");
        lsh_printf("--------------------------------------------------------------------------\r\n");
        
        
        total_run_time /= 1000;
        if(total_run_time < 1){
            total_run_time = 1;
        }
        
        for(i = 0;i < task_num;i++){
            lsh_printf("%3d %-18s  %4d       %-11s  %8d         %3d.%1d%%\r\n",\
                        task_status_array[i].xTaskNumber,
                        task_status_array[i].pcTaskName,\
                        task_status_array[i].uxCurrentPriority,\
                        status_string[task_status_array[i].eCurrentState],\
                        task_status_array[i].usStackHighWaterMark,\
                        (task_status_array[i].ulRunTimeCounter / total_run_time) / 10,
                        (task_status_array[i].ulRunTimeCounter / total_run_time) % 10);
        }
        
        lsh_printf("--------------------------------------------------------------------------\r\n");
        
        vPortFree(task_status_array);
        
    }else{
        lsh_printf("Can not obtain info of tasks\r\n");
        lsh_printf("ERROR: lack of memory\r\n");
        task_num = 0;
    }
    
    return 0;
}

#include "stm32f4xx.h"

int reboot(int argc,char *argv[])
{
    lsh_printf("System will reboot in 3 seconds\r\n");
    lt_msleep(3000);
    NVIC_SystemReset();
    return 0;
}

#include "imu.h"
#include "att_est.h"
#include "pos_est.h"
#include "gps.h"

int mavlink_main(int argc,char *argv[]);
int monitor_main(int argc,char *argv[]);;
int baro_main(int argc,char *argv[]);
int actuator_main(int argc,char *argv[]);
int  manual_main(int argc,char *argv[]);
int param_main(int argc, char *argv[]);
int calibrator_main(int argc,char *argv[]);

syscall default_cmd_list[]={
    {"help" , lsh_help},
    {"hello", lsh_hello},
    {"imu",   imu_main},
    {"baro",  baro_main},
    {"mavlink",mavlink_main},
    {"monitor",monitor_main},
    {"ps",list_thread},
    {"att_est",att_est_main},
    {"actuator",actuator_main},
    {"reboot",reboot},
    {"manual",manual_main},
    {"param",param_main},
    {"calibrator",calibrator_main},
    {"gps",gps_main},
    {"pos",pos_est_main},
};

syscall *cmd_list_begin = &default_cmd_list[0];
syscall *cmd_list_end   = &default_cmd_list[sizeof(default_cmd_list)/sizeof(syscall)];

mutex_t lsh_mutex;
lsh default_shell;

void lt_lsh_set_console(lsh *_shell,char* device)
{
    int new_device = -1;
    
    struct lt_serial_cfg_s cfg = serial_default_cfg;

    new_device = lt_dev_open(device,O_RDWR | LT_DEVICE_FLAG_DMA_TX | LT_DEVICE_FLAG_DMA_RX);
    if(new_device > -1){
        if(_shell->console_fd > -1){
            lt_dev_close(_shell->console_fd);
        }
        _shell->console_fd = new_device;
        
        cfg.buad_rate = 115200;
        lt_dev_ioctl(_shell->console_fd,LT_DEVICE_CTRL_CONFIG,&cfg);
    }else{
		/* console device not not found */
	}
}


void lt_lsh_main(void *parameter)
{
	char buffer[128];
	int ret;
	int i;
	
	lsh_init(&default_shell);
	lt_lsh_set_console(&default_shell,SHELL_DEVICE);
	if(default_shell.console_fd < 0){
        /* console device not not found */
    }else{
        
		default_shell.kprintf("\r\n");

        default_shell.kprintf(LSH_PROMPT);
        
        while(1){
			ret = lt_dev_read(default_shell.console_fd,&buffer,128,0);
            if(ret > 0){
				for(i = 0; i < ret; i++){
					lsh_parse_char(&default_shell,buffer[i]);
				}
            }
			lt_msleep(20);
        }
    }
    lt_dev_close(default_shell.console_fd);
}


void lsh_put_string_to_console(lsh *_shell,char *str,unsigned int len)
{
    if(_shell->console_fd > -1)
        lt_dev_write(_shell->console_fd,str,len,0);
}

void lsh_printf(const char *fmt, ...)
{
    va_list args;
    unsigned int length;
    char buff[256];

    va_start(args, fmt);
    
    length = vsprintf(buff, fmt, args);
    if (length > 255)
        length = 255;
    lsh_put_string_to_console(&default_shell,buff,length);

    va_end(args);
}


#endif
