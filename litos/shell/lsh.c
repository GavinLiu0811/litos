/**
 * @file lsh.c
 * @brief 轻量级 Shell（LSH）实现
 *
 * LSH (Lightweight SHell) 是为嵌入式系统设计的微型命令行解释器。
 * 提供完整的交互式 Shell 体验，包括：
 * - 行编辑（插入/退格/左右移动光标）
 * - 命令历史（上下键翻阅）
 * - Tab 自动补全
 * - 命令分割与执行
 * - 命令注册宏支持
 *
 * @author Gavin Liu
 * @version v0.1
 *
 * @note 移植步骤：
 *       1. 调用 lsh_parse_char() 处理从 UART 接收的字符
 *       2. 实现 lsh_put_string_to_console() 向 UART 输出字符串
 *       3. 注册命令到命令列表
 *
 * ChangeLog:
 * - 2015-09-09: Gavin Liu - first version
 * - 2025-06-26: Gavin Liu - Fix bugs:
 *   - Fixed command matching logic
 *   - Added safe memory operations
 *   - Improved tab completion edge cases
 *   - Reintegrated full shell logic with enhancements
 * - Added new feature: Add command export macro
 */

#include "lsh.h"
#include "stdbool.h"
#include "string.h"

#if LSH_ENABLE

/**
 * @brief 安全字符串复制
 *
 * 带长度限制的 strcpy，确保不会溢出目标缓冲区。
 *
 * @param[out] dest    目标缓冲区
 * @param[in]  src     源字符串
 * @param[in]  max_len 目标缓冲区最大长度
 */
static void safe_strcpy(char* dest, const char* src, int max_len)
{
    int i = 0;
    while (i < max_len - 1 && src[i]) {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
}

/**
 * @brief 安全字符串连接
 *
 * 带长度限制的 strcat，确保不会溢出目标缓冲区。
 *
 * @param[out] dest    目标缓冲区（已存在的字符串后追加）
 * @param[in]  src     待追加的源字符串
 * @param[in]  max_len 目标缓冲区最大长度
 */
static void safe_strcat(char* dest, const char* src, int max_len)
{
    int i = strlen(dest);
    int j = 0;
    while (i < max_len - 1 && src[j]) {
        dest[i++] = src[j++];
    }
    dest[i] = '\0';
}

/**
 * @brief 计算两个字符串的公共前缀长度
 *
 * @param[in] str1 字符串1
 * @param[in] str2 字符串2
 *
 * @return 公共前缀的字符数
 */
int lsh_get_same_len(const char* str1, const char* str2)
{
    int i = 0;
    while (str1[i] && str2[i]) {
        if (str1[i] != str2[i]) break;
        i++;
    }
    return i;
}

/**
 * @brief 在命令列表中查找匹配的命令
 *
 * 精确匹配：命令名必须与输入字符串完全一致。
 *
 * @param[in] _shell LSH Shell 实例指针
 * @param[in] cmd    待查找的命令名称
 *
 * @return 命令处理函数指针，未找到则返回 NULL
 */
cmd_func lsh_find_cmd(lsh* _shell, char* cmd)
{
    lsh_command_s* index;
    int cmd_len = strlen(cmd);

    lsh_cmd_lock();
    for (index = _shell->lsh_cmd_list_begin; index < _shell->lsh_cmd_list_end; index++) {
        if ((strlen(index->name) == cmd_len) && (strncmp(index->name, cmd, cmd_len) == 0)) {
            lsh_cmd_unlock();
            return index->cmd;
        }
    }
    lsh_cmd_unlock();
    return 0;
}

/**
 * @brief 锁定命令列表（多线程安全）
 *
 * 在 RT-Thread 环境下获取互斥锁。
 */
void lsh_cmd_lock(void)
{
#ifdef LSH_USING_RT_THREAD
    rt_mutex_take(lsh_mutex, RT_WAITING_FOREVER);
#endif
}

/**
 * @brief 解锁命令列表
 *
 * 在 RT-Thread 环境下释放互斥锁。
 */
void lsh_cmd_unlock(void)
{
#ifdef LSH_USING_RT_THREAD
    rt_mutex_release(lsh_mutex);
#endif
}

/**
 * @brief 初始化 LSH Shell
 *
 * 清空输入缓冲区、历史记录、重置光标位置和状态机，
 * 设置命令列表范围和打印函数。
 *
 * @param[in,out] _shell           LSH Shell 实例指针
 * @param[in]     cmd_list_start   命令列表起始指针
 * @param[in]     cmd_list_end     命令列表结束指针
 */
void lsh_init(lsh* _shell, lsh_command_s* cmd_list_start, lsh_command_s* cmd_list_end)
{
    int i, j;
    for (i = 0; i < LSH_STRING_MAX; i++) {
        _shell->line[i] = '\0';
        _shell->tab_old_cmd[i] = '\0';
    }
#if LSH_HISTORY_ENABLE
    for (i = 0; i < LSH_HISTORY_DEPTH; i++)
        for (j = 0; j < LSH_STRING_MAX; j++)
            _shell->history[i][j] = '\0';
    _shell->history_wpos = 0;
    _shell->history_rpos = 0;
#endif

#ifdef LSH_USING_RT_THREAD
    _shell->console_device = RT_NULL;
    lsh_mutex = rt_mutex_create("lsh lock", RT_IPC_FLAG_PRIO);
#endif
#ifdef LSH_USING_LITOS
    _shell->console_fd = -1;
#endif
    _shell->line_curpos = 0;
    _shell->line_length = 0;
    _shell->tab_count = 0;
    _shell->state = LSH_WAIT_CHAR;

    _shell->kprintf = lsh_printf;
    _shell->lsh_cmd_list_begin = cmd_list_start;
    _shell->lsh_cmd_list_end = cmd_list_end;
}

/**
 * @brief 解析一个输入字符（状态机）
 *
 * 处理从串口接收的每个字符，实现三态输入状态机：
 * - LSH_WAIT_CHAR：处理普通字符、回车、退格、Tab、ESC
 * - LSH_WAIT_SPEC_KEY：等待 CSI [ 序列
 * - LSH_WAIT_FUNC_KEY：处理方向键编码
 *
 * @param[in,out] _shell LSH Shell 实例指针
 * @param[in]     ch     输入的字符
 *
 * @return 0 处理完成
 */
int lsh_parse_char(lsh* _shell, char ch)
{
    int i;
    switch (_shell->state) {
    case LSH_WAIT_CHAR:
        /* ---- ESC 开始转义序列 ---- */
        if (ch == 0x1b) {
            _shell->state = LSH_WAIT_SPEC_KEY;

        /* ---- 回车/换行：执行命令 ---- */
        } else if (ch == '\r' || ch == '\n') {
            if (_shell->line_length == 0) {
                _shell->kprintf("\r\n");
                _shell->kprintf(LSH_PROMPT);
            } else {
#if LSH_HISTORY_ENABLE
                lsh_push_history(_shell);
#endif
                _shell->kprintf("\r\n");
                lsh_exec(_shell, _shell->line, _shell->line_length);
                _shell->kprintf(LSH_PROMPT);
                for (i = 0; i < _shell->line_length; i++)
                    _shell->line[i] = '\0';
                _shell->line_length = 0;
                _shell->line_curpos = 0;
                _shell->tab_count = 0;
                _shell->tab_old_cmd[0] = '\0';
            }

        /* ---- 退格/删除 ---- */
        } else if (ch == 0x7f || ch == 0x08) {
            if ((_shell->line_length > 0) && (_shell->line_curpos > 0)) {
                _shell->line_curpos--;
                _shell->line_length--;
                for (i = _shell->line_curpos; i < _shell->line_length; i++)
                    _shell->line[i] = _shell->line[i + 1];
                _shell->line[_shell->line_length] = '\0';
                _shell->kprintf("\b%s \b", &_shell->line[_shell->line_curpos]);
                for (i = _shell->line_curpos; i < _shell->line_length + 1; i++)
                    _shell->kprintf("\b");
            }

        /* ---- Tab 自动补全 ---- */
        } else if (ch == '\t') {
            lsh_auto_complete(_shell, _shell->line);

        /* ---- 普通字符输入 ---- */
        } else {
            if (_shell->line_length < LSH_STRING_MAX - 1) {
                if (_shell->line_curpos < _shell->line_length) {
                    /* 在中间位置插入字符 */
                    for (i = _shell->line_length; i > _shell->line_curpos; i--)
                        _shell->line[i] = _shell->line[i - 1];
                    _shell->line[_shell->line_curpos] = ch;
                    _shell->line_length++;
                    _shell->line[_shell->line_length] = '\0';
                    _shell->kprintf("%s", &_shell->line[_shell->line_curpos]);
                    for (i = _shell->line_curpos; i < _shell->line_length - 1; i++)
                        _shell->kprintf("\b");
                    _shell->line_curpos++;
                } else {
                    /* 在末尾追加字符 */
                    _shell->line[_shell->line_curpos++] = ch;
                    _shell->line_length++;
                    _shell->line[_shell->line_curpos] = '\0';
                    _shell->kprintf("%c", ch);
                }
            }
        }
        break;

    case LSH_WAIT_SPEC_KEY:
        if (ch == 0x5b)            /* '[' */
            _shell->state = LSH_WAIT_FUNC_KEY;
        break;

    case LSH_WAIT_FUNC_KEY:
        _shell->state = LSH_WAIT_CHAR;
        if (ch == 0x41) {          /* 上方向键 ↑ */
#if LSH_HISTORY_ENABLE
            lsh_history_move_back(_shell);
#endif
        } else if (ch == 0x42) {   /* 下方向键 ↓ */
#if LSH_HISTORY_ENABLE
            lsh_history_move_forward(_shell);
#endif
        } else if (ch == 0x44) {   /* 左方向键 ← */
            if (_shell->line_curpos > 0) {
                _shell->kprintf("\b");
                _shell->line_curpos--;
            }
        } else if (ch == 0x43) {   /* 右方向键 → */
            if (_shell->line_curpos < _shell->line_length) {
                _shell->kprintf("%c", _shell->line[_shell->line_curpos]);
                _shell->line_curpos++;
            }
        }
        break;
    }
    return 0;
}

/**
 * @brief 分割命令行字符串
 *
 * 将输入的命令行按空格和 Tab 分割为参数数组。
 * 支持双引号包裹的参数（""），引号内的空格不会被分割。
 *
 * @param[in]  cmd    命令行字符串（会被修改，插入 '\0' 作为分割符）
 * @param[in]  length 命令行长度
 * @param[out] argv   参数指针数组
 *
 * @return 参数个数（argc）
 */
int lsh_split(char* cmd, unsigned char length, char* argv[LSH_ARG_MAX])
{
    char* ptr = cmd;
    unsigned char argc = 0, position = 0;

    while (position < length && argc < LSH_ARG_MAX) {
        /* 跳过空白分隔符 */
        while ((*ptr == ' ' || *ptr == '\t') && position < length) {
            *ptr++ = '\0';
            position++;
        }
        if (position >= length) break;

        /* 处理双引号包裹的参数 */
        if (*ptr == '"') {
            ptr++;
            position++;
            argv[argc++] = ptr;
            while (*ptr != '"' && position < length) {
                ptr++;
                position++;
            }
            *ptr++ = '\0';
            position++;
        } else {
            /* 普通参数 */
            argv[argc++] = ptr;
            while (*ptr != ' ' && *ptr != '\t' && position < length) {
                ptr++;
                position++;
            }
        }
    }
    return argc;
}

/**
 * @brief 执行内置命令查找与调用
 *
 * 分割命令行，查找匹配的命令函数并执行。
 *
 * @param[in]  _shell LSH Shell 实例指针
 * @param[in]  cmd   命令行字符串
 * @param[in]  len   命令行长度
 * @param[out] ret   命令返回值
 *
 * @retval 0   命令执行成功
 * @retval -1  参数不足（命令行无有效命令名）
 * @retval -2  命令未找到
 */
int lsh_exec_buildin_cmd(lsh* _shell, char* cmd, unsigned char len, int* ret)
{
    int argc;
    char* argv[LSH_ARG_MAX];

    memset(argv, 0, sizeof(argv));
    argc = lsh_split(cmd, len, argv);
    if (argc < 1) return -1;

    cmd_func fun = lsh_find_cmd(_shell, argv[0]);
    if (!fun) return -2;

    *ret = fun(argc, argv);
    return 0;
}

/**
 * @brief 执行 Shell 命令
 *
 * 跳过前导空白，解析并执行命令。如果命令未找到则打印错误提示。
 *
 * @param[in,out] _shell LSH Shell 实例指针
 * @param[in]     cmd    命令行字符串
 * @param[in]     len    命令行长度
 *
 * @retval >=0 命令返回值
 * @retval -1  空命令
 */
int lsh_exec(lsh* _shell, char* cmd, unsigned char len)
{
    int ret, cmd_ret;
    while (*cmd == ' ' || *cmd == '\t') {
        cmd++;
        len--;
    }
    if (len == 0) return -1;

    ret = lsh_exec_buildin_cmd(_shell, cmd, len, &cmd_ret);
    if (ret == 0) return cmd_ret;

    if (ret == -2)
        _shell->kprintf("lsh: command not found\r\n");

    return ret;
}

/**
 * @brief 将当前行推入历史记录
 *
 * @param[in,out] _shell LSH Shell 实例指针
 *
 * @return 0 成功
 */
int lsh_push_history(lsh* _shell)
{
    safe_strcpy(_shell->history[_shell->history_wpos % LSH_HISTORY_DEPTH], _shell->line, LSH_STRING_MAX);
    _shell->history_wpos++;
    if (_shell->history_wpos > LSH_HISTORY_DEPTH * 1000)
        _shell->history_wpos -= LSH_HISTORY_DEPTH * 1000;
    _shell->history_curpos = _shell->history_wpos;
    return 0;
}

/**
 * @brief 历史记录向后翻（上方向键）
 *
 * 显示上一条历史命令。
 *
 * @param[in,out] _shell LSH Shell 实例指针
 *
 * @return 0 成功
 */
int lsh_history_move_back(lsh* _shell)
{
    if (_shell->history_curpos > 0) {
        _shell->history_curpos--;
        safe_strcpy(_shell->line, _shell->history[_shell->history_curpos % LSH_HISTORY_DEPTH], LSH_STRING_MAX);
        _shell->kprintf("\033[2K\r%s%s", LSH_PROMPT, _shell->line);
        _shell->line_length = strlen(_shell->line);
        _shell->line_curpos = _shell->line_length;
    }
    return 0;
}

/**
 * @brief 历史记录向前翻（下方向键）
 *
 * 显示下一条历史命令。
 *
 * @param[in,out] _shell LSH Shell 实例指针
 *
 * @return 0 成功
 */
int lsh_history_move_forward(lsh* _shell)
{
    if (_shell->history_curpos < _shell->history_wpos) {
        _shell->history_curpos++;
        safe_strcpy(_shell->line, _shell->history[_shell->history_curpos % LSH_HISTORY_DEPTH], LSH_STRING_MAX);
        _shell->kprintf("\033[2K\r%s%s", LSH_PROMPT, _shell->line);
        _shell->line_length = strlen(_shell->line);
        _shell->line_curpos = _shell->line_length;
    }
    return 0;
}

/**
 * @brief Tab 自动补全
 *
 * 根据当前输入的前缀，在命令列表中查找匹配的命令：
 * - 无匹配：不做任何操作
 * - 唯一匹配：自动补全剩余部分
 * - 多匹配（首次 Tab）：补全到公共前缀
 * - 多匹配（第二次 Tab 且输入未变）：列出所有匹配的命令
 *
 * @param[in,out] _shell LSH Shell 实例指针
 * @param[in]     str    当前输入行
 */
void lsh_auto_complete(lsh* _shell, char* str)
{
    lsh_command_s* index;
    lsh_command_s* matched = NULL;
    int min_common_len = LSH_CMD_NAME_MAX;
    int match_count = 0;

    lsh_cmd_lock();

    /* 遍历命令列表，统计匹配项 */
    for (index = _shell->lsh_cmd_list_begin; index < _shell->lsh_cmd_list_end; index++) {
        if (strncmp(index->name, str, strlen(str)) == 0) {
            if (match_count == 0) {
                matched = index;
                min_common_len = strlen(index->name);
            } else {
                int common_len = lsh_get_same_len(matched->name, index->name);
                if (common_len < min_common_len)
                    min_common_len = common_len;
            }
            match_count++;
        }
    }

    if (match_count == 0) {
        /* 无匹配 */
        _shell->tab_count = 0;
        _shell->tab_old_cmd[0] = '\0';
    } else if (match_count == 1) {
        /* 唯一匹配：自动补全 */
        const char* name = matched->name;
        int len = strlen(name);
        if (_shell->line_length < len) {
            for (int i = _shell->line_length; i < len; ++i) {
                _shell->line[i] = name[i];
                _shell->kprintf("%c", name[i]);
            }
            _shell->line[len] = '\0';
            _shell->line_length = len;
            _shell->line_curpos = len;
        }
        _shell->tab_count = 0;
        _shell->tab_old_cmd[0] = '\0';
    } else {
        /* 多匹配 */
        if (_shell->tab_count == 0) {
            /* 首次 Tab：补全到公共前缀 */
            for (int i = _shell->line_length; i < min_common_len; ++i) {
                _shell->line[i] = matched->name[i];
                _shell->kprintf("%c", matched->name[i]);
            }
            _shell->line[min_common_len] = '\0';
            _shell->line_length = min_common_len;
            _shell->line_curpos = min_common_len;
            safe_strcpy(_shell->tab_old_cmd, _shell->line, LSH_STRING_MAX);
            _shell->tab_count = 1;
        } else if (_shell->tab_count == 1) {
            /* 第二次 Tab（输入未变）：列出全部匹配 */
            if (strncmp(str, _shell->tab_old_cmd, LSH_STRING_MAX) == 0) {
                _shell->kprintf("\r\n");
                int count = 0;
                for (index = _shell->lsh_cmd_list_begin; index < _shell->lsh_cmd_list_end; index++) {
                    if (strncmp(index->name, str, strlen(str)) == 0) {
                        _shell->kprintf("%-*s ", LSH_CMD_NAME_MAX, index->name);
                        if (++count % 5 == 0)
                            _shell->kprintf("\r\n");
                    }
                }
                if (count % 5 != 0)
                    _shell->kprintf("\r\n");
                _shell->kprintf("%s%s", LSH_PROMPT, _shell->line);
            }
            _shell->tab_count = 0;
            _shell->tab_old_cmd[0] = '\0';
        }
    }

    lsh_cmd_unlock();
}

#endif /* LSH_ENABLE */
