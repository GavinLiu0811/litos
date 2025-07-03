/*
 * @file          lsh.c
 * @author        Gavin Liu
 * @version       v0.1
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
 *                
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

#include "lsh.h"
#include "stdbool.h"
#include "string.h"

#if LSH_ENABLE

static void safe_strcpy(char* dest, const char* src, int max_len)
{
    int i = 0;
    while (i < max_len - 1 && src[i]) {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
}

static void safe_strcat(char* dest, const char* src, int max_len)
{
    int i = strlen(dest);
    int j = 0;
    while (i < max_len - 1 && src[j]) {
        dest[i++] = src[j++];
    }
    dest[i] = '\0';
}

int lsh_get_same_len(const char* str1, const char* str2)
{
    int i = 0;
    while (str1[i] && str2[i]) {
        if (str1[i] != str2[i]) break;
        i++;
    }
    return i;
}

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

void lsh_cmd_lock(void)
{
#ifdef LSH_USING_RT_THREAD
    rt_mutex_take(lsh_mutex, RT_WAITING_FOREVER);
#endif
}

void lsh_cmd_unlock(void)
{
#ifdef LSH_USING_RT_THREAD
    rt_mutex_release(lsh_mutex);
#endif
}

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

int lsh_parse_char(lsh* _shell, char ch)
{
    int i;
    switch (_shell->state) {
    case LSH_WAIT_CHAR:
        if (ch == 0x1b) {
            _shell->state = LSH_WAIT_SPEC_KEY;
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
        } else if (ch == '\t') {
            lsh_auto_complete(_shell, _shell->line);
        } else {
            if (_shell->line_length < LSH_STRING_MAX - 1) {
                if (_shell->line_curpos < _shell->line_length) {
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
                    _shell->line[_shell->line_curpos++] = ch;
                    _shell->line_length++;
                    _shell->line[_shell->line_curpos] = '\0';
                    _shell->kprintf("%c", ch);
                }
            }
        }
        break;
    case LSH_WAIT_SPEC_KEY:
        if (ch == 0x5b)
            _shell->state = LSH_WAIT_FUNC_KEY;
        break;
    case LSH_WAIT_FUNC_KEY:
        _shell->state = LSH_WAIT_CHAR;
        if (ch == 0x41) {
#if LSH_HISTORY_ENABLE
            lsh_history_move_back(_shell);
#endif
        } else if (ch == 0x42) {
#if LSH_HISTORY_ENABLE
            lsh_history_move_forward(_shell);
#endif
        } else if (ch == 0x44) {
            if (_shell->line_curpos > 0) {
                _shell->kprintf("\b");
                _shell->line_curpos--;
            }
        } else if (ch == 0x43) {
            if (_shell->line_curpos < _shell->line_length) {
                _shell->kprintf("%c", _shell->line[_shell->line_curpos]);
                _shell->line_curpos++;
            }
        }
        break;
    }
    return 0;
}

int lsh_split(char* cmd, unsigned char length, char* argv[LSH_ARG_MAX])
{
    char* ptr = cmd;
    unsigned char argc = 0, position = 0;

    while (position < length && argc < LSH_ARG_MAX) {
        while ((*ptr == ' ' || *ptr == '\t') && position < length) {
            *ptr++ = '\0';
            position++;
        }
        if (position >= length) break;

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
            argv[argc++] = ptr;
            while (*ptr != ' ' && *ptr != '\t' && position < length) {
                ptr++;
                position++;
            }
        }
    }
    return argc;
}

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

int lsh_push_history(lsh* _shell)
{
    safe_strcpy(_shell->history[_shell->history_wpos % LSH_HISTORY_DEPTH], _shell->line, LSH_STRING_MAX);
    _shell->history_wpos++;
    if (_shell->history_wpos > LSH_HISTORY_DEPTH * 1000)
        _shell->history_wpos -= LSH_HISTORY_DEPTH * 1000;
    _shell->history_curpos = _shell->history_wpos;
    return 0;
}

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


void lsh_auto_complete(lsh* _shell, char* str)
{
    lsh_command_s* index;
    lsh_command_s* matched = NULL;
    int min_common_len = LSH_CMD_NAME_MAX;
    int match_count = 0;

    lsh_cmd_lock();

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
        _shell->tab_count = 0;
        _shell->tab_old_cmd[0] = '\0';
    } else if (match_count == 1) {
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
        if (_shell->tab_count == 0) {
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
#endif
