/**
 * @file lsh.h
 * @brief 轻量级 Shell（LSH）头文件
 *
 * 定义 LSH 轻型 Shell 的数据结构、常量和接口函数。
 * LSH 是一个可移植的嵌入式 Shell 实现，支持：
 * - 行编辑（退格、左右方向键）
 * - 命令历史记录（上下方向键）
 * - Tab 自动补全
 * - 命令注册宏
 * - 多操作系统支持（RT-Thread / LiteOS）
 *
 * @author Gavin Liu
 * @version v0.1
 *
 * @note 移植步骤：
 *       1. 调用 lsh_parse_char() 处理从 UART 接收的字符
 *       2. 实现 lsh_printf() 向 UART 输出字符串
 *       3. 注册命令到命令列表
 *
 * ChangeLog:
 * - 2015-09-09: Gavin Liu - initial version
 * - 2025-06-26: Gavin Liu - 修复命令匹配逻辑、安全内存操作、Tab 补全边界情况、
 *                           重构 Shell 完整逻辑、添加命令导出宏
 */

#ifndef _L_SHELL_H_
#define _L_SHELL_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/** @brief LSH 功能使能开关 */
#define LSH_ENABLE 1

//#define LSH_USING_RT_THREAD
#define LSH_USING_LITOS  /**< 当前使能 LiteOS 平台 */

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
#define LSH_CMD_NAME_MAX    LT_MAX_OBJ_NAME_LEN  /**< 命令名称最大长度 */
#define LSH_STRING_MAX      LT_SHELL_MAX_STRING_LEN /**< 输入行最大长度 */
#define LSH_HISTORY_DEPTH   LT_SHELL_MAX_HISTORY_DEPTH /**< 历史记录深度 */
#define LSH_HISTORY_ENABLE  LT_SHELL_HISTORY_ENABLE    /**< 历史记录使能 */
#define LSH_PROMPT          "lsh$"                     /**< Shell 提示符 */
#define LSH_ARG_MAX         LT_SHELL_MAX_ARG_NUM       /**< 最大参数个数 */
#endif

/**
 * @enum lsh_input_state
 * @brief LSH 输入状态机状态
 */
typedef enum {
    LSH_WAIT_CHAR = 0,      /**< 等待普通字符 */
    LSH_WAIT_SPEC_KEY,      /**< 收到 ESC (0x1B)，等待后续 */
    LSH_WAIT_FUNC_KEY,      /**< 收到 '[', 等待功能键编码 */
} lsh_input_state;

/**
 * @brief 命令处理函数指针类型
 */
typedef int (*cmd_func)(int argc, char* argv[]);

/**
 * @struct lsh_command_s
 * @brief 命令表项结构
 *
 * 每个命令项包含命令名称和对应的处理函数。
 */
typedef struct {
    char name[LSH_CMD_NAME_MAX]; /**< 命令名称 */
    cmd_func cmd;                /**< 命令处理函数指针 */
} lsh_command_s;

/**
 * @def LSH_REGISTER_CMD
 * @brief 命令注册宏
 *
 * 将命令结构体放入 .cmdlist 段，由链接器自动收集。
 *
 * @param[in] name_str 命令名字符串
 * @param[in] func     命令处理函数名
 */
#define LSH_REGISTER_CMD(name_str, func) \
    static const lsh_command_s __attribute__((section(".cmdlist"))) \
    _cmd_##func = { name_str, func }

/**
 * @struct lsh
 * @brief LSH Shell 主结构体
 *
 * 包含输入行缓冲区、光标位置、输入状态机、命令列表指针、
 * 历史记录、控制台设备等全部 Shell 运行状态。
 */
typedef struct {
    char line[LSH_STRING_MAX];              /**< 当前输入行缓冲区 */
    unsigned int line_length;               /**< 当前输入长度 */
    unsigned int line_curpos;               /**< 当前光标位置 */
    lsh_input_state state;                  /**< 输入状态机状态 */
    lsh_command_s* lsh_cmd_list_begin;      /**< 命令列表起始指针 */
    lsh_command_s* lsh_cmd_list_end;        /**< 命令列表结束指针 */
    unsigned char tab_count;                /**< Tab 补全计数器 */
    char tab_old_cmd[LSH_STRING_MAX];       /**< 上一次 Tab 补全时的输入 */
    void (*kprintf)(const char* fmt, ...);  /**< 内核打印函数指针 */
#if LSH_HISTORY_ENABLE
    char history[LSH_HISTORY_DEPTH][LSH_STRING_MAX]; /**< 历史记录缓冲区 */
    unsigned int history_curpos;            /**< 历史记录当前浏览位置 */
    unsigned int history_wpos;              /**< 历史记录写入位置 */
    unsigned int history_rpos;              /**< 历史记录读取位置 */
#endif
#ifdef LSH_USING_RT_THREAD
    rt_device_t console_device;             /**< RT-Thread 控制台设备 */
    struct rt_semaphore lsh_sem;            /**< LSH 信号量 */
    struct rt_mutex* lsh_mutex;             /**< LSH 互斥锁 */
#endif
#ifdef LSH_USING_LITOS
    int console_fd;                         /**< LiteOS 控制台文件描述符 */
    sem_t lsh_sem;                          /**< LSH 信号量 */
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

#endif /* LSH_ENABLE */

#ifdef __cplusplus
}
#endif

#endif /* _L_SHELL_H_ */
