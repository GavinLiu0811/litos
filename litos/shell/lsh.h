/*
 * @file          lsh.c
 * @author        Gavin Liu
 * @version       v0.1
 *
 * @brief         lsh is lightweight implementation of shell,it is easy to port to standalone or os environment.
 *                Steps to porting 
 *                1. call lsh_parse_char() to handle a character received from uart.
 *                2. implement lsh_put_string_to_console() to print string to uart.
 *                3. enjoy
 *
 *                How to add a command
 *                1. implement a function to handle command
 *                2. add function to default_cmd_list[] in lsh_cmd.c with a command name.
 *                   format: {"name",function},
 * Change Logs:
 * Date           Author       Notes
 * 2015-09-09     Gavin Liu    the first version
 * 2025-06-26     Gavin Liu    Fix some bugs:
 *                               - Fixed command matching logic
 *                               - Added safe memory operations
 *                               - Improved tab completion edge cases
 *                               - Reintegrated full shell logic with enhancements
 *                             Add a new features: Add command export macro
 */


#ifndef _L_SHELL_H_
#define _L_SHELL_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define LSH_ENABLE 1
//#define LSH_USING_RT_THREAD
#define LSH_USING_LITOS

#ifdef LSH_USING_RT_THREAD
#include "rtthread.h"
#define LSH_CMD_NAME_MAX    16
#define LSH_STRING_MAX      128
#define LSH_HISTORY_DEPTH   8
#define LSH_HISTORY_ENABLE  1
#define LSH_PROMPT          "lsh$"
#define LSH_ARG_MAX         10
#endif

#ifdef LSH_USING_LITOS
#include "litos.h"
#define LSH_CMD_NAME_MAX    LT_MAX_OBJ_NAME_LEN
#define LSH_STRING_MAX      LT_SHELL_MAX_STRING_LEN
#define LSH_HISTORY_DEPTH   LT_SHELL_MAX_HISTORY_DEPTH
#define LSH_HISTORY_ENABLE  LT_SHELL_HISTORY_ENABLE
#define LSH_PROMPT          "lsh$"
#define LSH_ARG_MAX         LT_SHELL_MAX_ARG_NUM
#endif

typedef enum {
    LSH_WAIT_CHAR = 0,
    LSH_WAIT_SPEC_KEY,
    LSH_WAIT_FUNC_KEY,
} lsh_input_state;

typedef int (*cmd_func)(int argc, char* argv[]);

typedef struct {
    char name[LSH_CMD_NAME_MAX];
    cmd_func cmd;
} lsh_command_s;

#define LSH_REGISTER_CMD(name_str, func) \
    static const lsh_command_s __attribute__((section(".cmdlist"))) \
    _cmd_##func = { name_str, func }

typedef struct {
    char line[LSH_STRING_MAX];
    unsigned int line_length;
    unsigned int line_curpos;
    lsh_input_state state;
    lsh_command_s* lsh_cmd_list_begin;
    lsh_command_s* lsh_cmd_list_end;
    unsigned char tab_count;
    char tab_old_cmd[LSH_STRING_MAX];
    void (*kprintf)(const char* fmt, ...);
#if LSH_HISTORY_ENABLE
    char history[LSH_HISTORY_DEPTH][LSH_STRING_MAX];
    unsigned int history_curpos;
    unsigned int history_wpos;
    unsigned int history_rpos;
#endif
#ifdef LSH_USING_RT_THREAD
    rt_device_t console_device;
    struct rt_semaphore lsh_sem;
    struct rt_mutex* lsh_mutex;
#endif
#ifdef LSH_USING_LITOS
    int console_fd;
    sem_t lsh_sem;
#endif
} lsh;

#if LSH_ENABLE
void lsh_init(lsh* shell, lsh_command_s* cmd_list_start, lsh_command_s* cmd_list_end);
int  lsh_parse_char(lsh* shell, char ch);
int  lsh_exec(lsh* shell, char* cmd, unsigned char len);
int  lsh_get_same_len(const char* str1, const char* str2);
void lsh_cmd_lock(void);
void lsh_cmd_unlock(void);
void lsh_auto_complete(lsh* shell, char* str);
cmd_func lsh_find_cmd(lsh* shell, char* cmd);
int  lsh_exec_buildin_cmd(lsh* shell, char* cmd, unsigned char len, int* ret);
int  lsh_push_history(lsh* shell);
int  lsh_history_move_back(lsh* shell);
int  lsh_history_move_forward(lsh* shell);
int  lsh_split(char* cmd, unsigned char length, char* argv[LSH_ARG_MAX]);
void lsh_printf(const char* fmt, ...);
#endif

#ifdef __cplusplus
}
#endif

#endif /* _L_SHELL_H_ */