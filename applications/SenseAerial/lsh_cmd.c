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
#include <string.h>
#include "hrtimer.h"
#include "vfs.h"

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

        struct dateval date   = hrtimer_get_date();
        struct timeval hrtime = hrtimer_get_time();

        lsh_printf("--------------------------------------------------------------------------\r\n");
        lt_msleep(10);
        lsh_printf("-----------------------     %4d-%02d-%02d %02d:%02d:%02d     ----------------------\r\n", date.year, date.month, date.day, date.hour, date.min, date.sec);
        lt_msleep(10);
        lsh_printf("--------------------------------------------------------------------------\r\n");
        lt_msleep(10);
        lsh_printf("system info: boot time: %6ds memory: %6d byte used, %6d bytes free\r\n", hrtime.tv_sec,
            configTOTAL_HEAP_SIZE - memory_lost, memory_lost);
        lt_msleep(10);
        lsh_printf("Threads: %3d\r\n", task_num);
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
                lt_msleep(50);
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

static int cmd_ls(int argc, char *argv[])
{
    const char *path = "/dev";
    uint32_t idx = 0;
    struct vfs_dirent_s dirent;

    if (argc > 1) {
        path = argv[1];
    }

    while (vfs_readdir(path, idx, &dirent) == VFS_OK) {
        lsh_printf("%s\r\n", dirent.name);
        idx++;
    }

    return 0;
}

static int cmd_cat(int argc, char *argv[])
{
    int fd;
    int n;
    char buf[64];

    if (argc < 2) {
        lsh_printf("usage: cat <path>\r\n");
        return -1;
    }

    fd = vfs_open(argv[1], VFS_O_RDONLY);
    if (fd < 0) {
        lsh_printf("open failed: %d\r\n", fd);
        return fd;
    }

    while ((n = vfs_read(fd, buf, sizeof(buf) - 1)) > 0) {
        buf[n] = '\0';
        lsh_printf("%s", buf);
    }

    lsh_printf("\r\n");
    vfs_close(fd);
    return 0;
}

static int cmd_echo(int argc, char *argv[])
{
    int fd;

    if (argc < 3) {
        lsh_printf("usage: echo <string> <path>\r\n");
        return -1;
    }

    fd = vfs_open(argv[2], VFS_O_WRONLY);
    if (fd < 0) {
        lsh_printf("open failed: %d\r\n", fd);
        return fd;
    }

    vfs_write(fd, argv[1], strlen(argv[1]));
    vfs_close(fd);
    return 0;
}

LSH_REGISTER_CMD("ls",   cmd_ls);
LSH_REGISTER_CMD("cat",  cmd_cat);
LSH_REGISTER_CMD("echo", cmd_echo);

LSH_REGISTER_CMD("help", lsh_help);
LSH_REGISTER_CMD("hello", lsh_hello);
LSH_REGISTER_CMD("date", lsh_date);
LSH_REGISTER_CMD("ps", list_thread);
LSH_REGISTER_CMD("reboot", reboot);

mutex_t lsh_mutex;
lsh default_shell;

#include "vfs.h"

void lt_lsh_set_console(lsh* _shell, char* device)
{
    int new_device = -1;

    struct lt_serial_cfg_s cfg = serial_default_cfg;

    new_device = vfs_open(device, O_RDWR | LT_DEVICE_FLAG_INT_TX | LT_DEVICE_FLAG_INT_RX);
    if (new_device > -1) {
        if (_shell->console_fd > -1) {
            vfs_close(_shell->console_fd);
        }
        _shell->console_fd = new_device;

        cfg.buad_rate = 115200;
        vfs_ioctl(_shell->console_fd, LT_DEVICE_CTRL_CONFIG, &cfg);
    } else {
        /* console device not found */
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
            ret = vfs_read(default_shell.console_fd, &buffer, 128);
            if (ret > 0) {
                for (i = 0; i < ret; i++) {
                    lsh_parse_char(&default_shell, buffer[i]);
                }
            }
            lt_msleep(20);
        }
    }
    vfs_close(default_shell.console_fd);
}

void lsh_put_string_to_console(lsh* _shell, char* str, unsigned int len)
{
    if (_shell->console_fd > -1)
        vfs_write(_shell->console_fd, str, len);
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
