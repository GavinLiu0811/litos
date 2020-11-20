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

#if LSH_ENABLE

int lsh_help(int argc,char* argv[]);
int lsh_hello(int argc,char* argv[]);
int app_imu_main(int argc,char *argv[]);
int mavlink_main(int argc,char *argv[]);

syscall default_cmd_list[]={
    {"help" , lsh_help},
    {"hello", lsh_hello},
    {"imu",   app_imu_main},
    {"mavlink",mavlink_main},
};

syscall *cmd_list_begin = &default_cmd_list[0];
syscall *cmd_list_end   = &default_cmd_list[sizeof(default_cmd_list)/sizeof(syscall)];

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


#endif
