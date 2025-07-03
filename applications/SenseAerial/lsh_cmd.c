/*
 * @file          lsh_cmd.c
 * @author        Gavin Liu
 * @version       v0.2
 *
 * Change Logs:
 * Date           Author       Notes
 * 2015-09-09     Gavin Liu    the first version
 * 2015-09-10     Gavin Liu    add tab auto complete feature
 */

#include "lsh_cmd.h"
#include "board.h"
#include "kserver.h"
#include <stdarg.h>
#include "hrtimer.h"

#if LSH_ENABLE

extern const lsh_command_s __start_cmdlist;
extern const lsh_command_s __stop_cmdlist;

int lsh_help(int argc, char* argv[])
{
    lsh_command_s* index;
    lsh_printf("LSH V0.3\r\n");
    lsh_printf("A lightweight shell!\r\n");

    lsh_printf("\r\nbuiltin commands:\r\n");
    for (index = &__start_cmdlist; index < &__stop_cmdlist; index++){
        lsh_printf("%s\r\n", index->name);
    }

    return 0;
}

int lsh_hello(int argc, char* argv[])
{
    lsh_printf("\r\nhello lsh!\r\n\r\n");
    return 0;
}

int lsh_date(int argc, char* argv[])
{
    struct dateval date = hrtimer_get_date();
    lsh_printf("%4d-%02d-%02d %02d:%02d:%02d\r\n", date.year, date.month, date.day, date.hour, date.min, date.sec);
    return 0;
}



#include "board.h"

int list_device(int argc, char* argv[])
{
    int i;
    int device_num;
    uint32_t infoArraySize;

    struct lt_dev_info_s *info;

    device_num = lt_dev_get_num();

    infoArraySize = device_num * sizeof(struct lt_dev_info_s);

    info = (struct lt_dev_info_s *)lt_malloc(infoArraySize);

    if (info != NULL) {
        device_num = lt_dev_get_info(info, device_num);
        lsh_printf("----------------------------------------------------------\r\n");
        lt_msleep(10);
        lsh_printf("name                flag        open flag       reference \r\n");
        lt_msleep(10);
        lsh_printf("----------------------------------------------------------\r\n");
        lt_msleep(10);
        
        for (i = 0; i < device_num; i++) {
            lsh_printf("%-18s  0x%08x  0x%08x         %2d\r\n", \
                info[i].name,info[i].flag,info[i].open_flag,info[i].ref_count);
            lt_msleep(10);
        }

        lsh_printf("----------------------------------------------------------\r\n");

        vPortFree(info);
    }
}

void board_reboot(void);

int reboot(int argc, char* argv[])
{
    lsh_printf("System will reboot in 3 seconds\r\n");
    lt_msleep(3000);
    board_reboot();
    return 0;
}

#include "task.h"

int list_thread(int argc, char* argv[])
{
    int i;
    int task_num;

    int memory_lost;

    TaskStatus_t* task_status_array;
    uint32_t total_run_time;
    uint32_t StatusArraySize;

    char* status_string[eInvalid + 1];

    status_string[eRunning]   = "Runing";
    status_string[eReady]     = "Ready";
    status_string[eBlocked]   = "Blocked";
    status_string[eSuspended] = "Suspended";
    status_string[eDeleted]   = "Deleted";
    status_string[eInvalid]   = "Invalid";

    task_num = uxTaskGetNumberOfTasks();

    StatusArraySize = task_num * sizeof(TaskStatus_t);

    task_status_array = (TaskStatus_t*)pvPortMalloc(StatusArraySize);

    if (task_status_array != NULL) {
        task_num = uxTaskGetSystemState(task_status_array, task_num, &total_run_time);
        memory_lost = xPortGetFreeHeapSize();

        struct timeval now  = hrtimer_get_time();
        struct dateval date = hrtimer_time_to_date(now);
        unsigned int offset = hrtimer_get_sec_offset();

        lsh_printf("--------------------------------------------------------------------------\r\n");
        lt_msleep(10);
        lsh_printf("-----------------------     %4d-%02d-%02d %02d:%02d:%02d     ----------------------\r\n", date.year, date.month, date.day, date.hour, date.min, date.sec);
        lt_msleep(10);
        lsh_printf("--------------------------------------------------------------------------\r\n");
        lt_msleep(10);
        lsh_printf("system info: boot time: %6ds memory: %6d byte used, %6d bytes free\r\n", (now.tv_sec - offset),
            configTOTAL_HEAP_SIZE - memory_lost, memory_lost);
        lt_msleep(10);
        lsh_printf("--------------------------------------------------------------------------\r\n");
        lt_msleep(10);
        lsh_printf(" id name                priority   state        stack remain    cpu usage \r\n");
        lt_msleep(10);
        lsh_printf("--------------------------------------------------------------------------\r\n");
        lt_msleep(10);

        total_run_time /= 1000;
        if (total_run_time < 1) {
            total_run_time = 1;
        }

        for (i = 0; i < task_num; i++) {
            lsh_printf("%3d %-18s  %4d       %-11s  %8d         %3d.%1d%%\r\n",
                task_status_array[i].xTaskNumber,
                task_status_array[i].pcTaskName,
                task_status_array[i].uxCurrentPriority,
                status_string[task_status_array[i].eCurrentState],
                task_status_array[i].usStackHighWaterMark,
                (task_status_array[i].ulRunTimeCounter / total_run_time) / 10,
                (task_status_array[i].ulRunTimeCounter / total_run_time) % 10);
                lt_msleep(10);
        }

        lsh_printf("--------------------------------------------------------------------------\r\n");

        vPortFree(task_status_array);

    } else {
        lsh_printf("Can not obtain info of tasks\r\n");
        lsh_printf("ERROR: lack of memory\r\n");
        task_num = 0;
    }

    return 0;
}

LSH_REGISTER_CMD("help", lsh_help);
LSH_REGISTER_CMD("hello", lsh_hello);
LSH_REGISTER_CMD("date", lsh_date);
LSH_REGISTER_CMD("ps", list_thread);
LSH_REGISTER_CMD("reboot", reboot);
LSH_REGISTER_CMD("dev", list_device);

mutex_t lsh_mutex;
lsh default_shell;

void lt_lsh_set_console(lsh* _shell, char* device)
{
    int new_device = -1;

    struct lt_serial_cfg_s cfg = serial_default_cfg;

    new_device = lt_dev_open(device, O_RDWR | LT_DEVICE_FLAG_INT_TX | LT_DEVICE_FLAG_INT_RX);
    if (new_device > -1) {
        if (_shell->console_fd > -1) {
            lt_dev_close(_shell->console_fd);
        }
        _shell->console_fd = new_device;

        cfg.buad_rate = 115200;
        lt_dev_ioctl(_shell->console_fd, LT_DEVICE_CTRL_CONFIG, &cfg);
    } else {
        /* console device not not found */
    }
}

void lt_lsh_main(void* parameter)
{
    char buffer[128];
    int ret;
    int i;

    lsh_init(&default_shell, &__start_cmdlist, &__stop_cmdlist);
    lt_lsh_set_console(&default_shell, SHELL_DEVICE);
    if (default_shell.console_fd < 0) {
        /* console device not not found */

        while(1){
            lt_sleep(10);
        }
    } else {
        default_shell.kprintf("\r\n");
        default_shell.kprintf("\r\n");

        default_shell.kprintf("**************************\r\n");
        default_shell.kprintf("**   Riding Camera v2   **\r\n");
        default_shell.kprintf("**************************\r\n");
        default_shell.kprintf("**      SenseTime       **\r\n");
        default_shell.kprintf("**************************\r\n");

        default_shell.kprintf("\r\n");
        default_shell.kprintf(LSH_PROMPT);

        while (1) {
            ret = lt_dev_read(default_shell.console_fd, &buffer, 128, 0);
            if (ret > 0) {
                for (i = 0; i < ret; i++) {
                    lsh_parse_char(&default_shell, buffer[i]);
                }
            }
            lt_msleep(20);
        }
    }
    lt_dev_close(default_shell.console_fd);
}

void lsh_put_string_to_console(lsh* _shell, char* str, unsigned int len)
{
    if (_shell->console_fd > -1)
        lt_dev_write(_shell->console_fd, str, len, 0);
}

void lsh_printf(const char* fmt, ...)
{
    unsigned int length;
    int8_t buf[256];
    va_list ap;

    va_start(ap, fmt);

    length = lt_vsprintf(buf, fmt, ap);

    va_end(ap);

    if (length > 255)
        length = 255;
    lsh_put_string_to_console(&default_shell, buf, length);
}

#endif
