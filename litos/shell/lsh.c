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
 */
 
#include "lsh.h"
#include "lsh_cmd.h"
#include "stdio.h"
#include "string.h"
#include "stdbool.h"
#include "stdarg.h"
#include "board.h"


#if LSH_ENABLE

int lsh_parse_char(lsh *_shell,char ch);
int lsh_exec(lsh *_shell,char* cmd,unsigned char len);
int lsh_split(char* cmd, unsigned char length, char* argv[LSH_ARG_MAX]);
int lsh_push_history(lsh *_shell);
int lsh_history_move_back(lsh *_shell);
int lsh_history_move_forward(lsh *_shell);
cmd_func lsh_get_cmd(char* cmd,unsigned char len);
void lsh_put_string_to_console(lsh *_shell,char *str,unsigned int len);
int  lsh_get_same_len(const char *str1, const char *str2);
void lsh_auto_complete(lsh *_shell,char* str);


void lsh_put_string_to_console(lsh *_shell,char *str,unsigned int len)
{
#ifdef LSH_USING_RT_THREAD
    if(_shell->console_device != RT_NULL)
        rt_device_write(_shell->console_device,0,str,len);
#endif 
	
#ifdef LSH_USING_LITOS
    if(_shell->console_fd > -1)
        lt_dev_write(_shell->console_fd,str,len,0);
#endif 
}



lsh default_shell;

#ifdef LSH_USING_RT_THREAD


rt_mutex_t lsh_mutex;

rt_err_t rt_lsh_rx_cb(rt_device_t dev, rt_size_t size)
{
    if(&default_shell.lsh_sem != RT_NULL){
        /* release semaphore to let shell thread rx data */
        rt_sem_release(&default_shell.lsh_sem);
    }
    return RT_EOK;
}

void rt_lsh_main(void *parameter)
{
    char buf[2];
    rt_thread_t self = RT_NULL;
    
    lsh_init(&default_shell);
    rt_sem_init(&(default_shell.lsh_sem), "lsh_rx", 0, 0);
    rt_lsh_set_console(&default_shell,LSH_DEVICE);
    self = rt_thread_self();
    self->user_data = (rt_uint32_t)&default_shell;
    if(default_shell.console_device == RT_NULL){
        rt_kprintf("can not find console device!\r\n");
    }else{
        rt_device_open(default_shell.console_device,RT_DEVICE_FLAG_RDWR | RT_DEVICE_FLAG_STREAM | RT_DEVICE_FLAG_INT_RX);
        
        
		default_shell.kprintf("\r");

        default_shell.kprintf(LSH_PROMPT);
        
        while(1){
            if (rt_sem_take(&default_shell.lsh_sem, RT_WAITING_FOREVER) != RT_EOK) continue;
            
            if(rt_device_read(default_shell.console_device,0,&buf,1) == 1){
                lsh_parse_char(&default_shell,buf[0]);
            }
        }
    }
    rt_kprintf("lsh start failed!\r\n");
	
}

void rt_lsh_set_console(lsh *_shell,char* device)
{
    rt_device_t new_device = RT_NULL;

    new_device = rt_device_find(device);
    if(new_device != RT_NULL){
        if(_shell->console_device != RT_NULL){
            rt_device_close(_shell->console_device);
            rt_device_set_rx_indicate(_shell->console_device,RT_NULL);
        }
        _shell->console_device = new_device;
        rt_device_set_rx_indicate(_shell->console_device,rt_lsh_rx_cb);
    }
}
#endif


#ifdef LSH_USING_LITOS

mutex_t lsh_mutex;

void lt_lsh_set_console(lsh *_shell,char* device)
{
    int new_device = -1;
    
    struct lt_serial_cfg_s cfg = serial_default_cfg;

    new_device = lt_dev_open(device,O_RDWR | LT_DEVICE_FLAG_INT_TX | LT_DEVICE_FLAG_INT_RX);
    if(new_device > -1){
        if(_shell->console_fd > -1){
            lt_dev_close(_shell->console_fd);
        }
        _shell->console_fd = new_device;
        
        cfg.buad_rate = 460800;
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


#endif

void lsh_init(lsh *_shell)
{
    int i,j;
    for(i = 0;i< LSH_STRING_MAX;i++){
        _shell->line[i] = '\0';
        _shell->tab_old_cmd[i] = '\0';
    }
#if LSH_HISTORY_ENABLE
    for(i = 0;i < LSH_HISTORY_DEPTH;i++)
        for(j = 0;j < LSH_STRING_MAX;j++)
            _shell->history[i][j] = '\0';
    _shell->history_wpos = 0;
    _shell->history_rpos = 0;
#endif    
    
#ifdef LSH_USING_RT_THREAD
    _shell->console_device = RT_NULL;
	lsh_mutex = rt_mutex_create("lsh lock",RT_IPC_FLAG_PRIO);
#endif
#ifdef LSH_USING_LITOS
	_shell->console_fd = -1;
#endif
    _shell->line_curpos = 0;
    _shell->line_length = 0;
    _shell->tab_count   = 0;
    _shell->state = LSH_WAIT_CHAR;
    
	_shell->kprintf = lsh_printf;
    _shell->lsh_cmd_list_begin = cmd_list_begin;
    _shell->lsh_cmd_list_end   = cmd_list_end;
}

void lsh_cmd_lock(void){
#ifdef LSH_USING_RT_THREAD
    rt_mutex_take(lsh_mutex,RT_WAITING_FOREVER);	
#endif	
}

static void lsh_cmd_unlock(void)
{
#ifdef LSH_USING_RT_THREAD
	rt_mutex_release(lsh_mutex);
#endif	
}

int lsh_parse_char(lsh *_shell,char ch)
{
    int i;
    /*
     * handle control key
     * up key  : 0x1b 0x5b 0x41
     * down key: 0x1b 0x5b 0x42
     * right key:0x1b 0x5b 0x43
     * left key: 0x1b 0x5b 0x44
     */
    switch(_shell->state)
    {
        case LSH_WAIT_CHAR:
            if (ch == 0x1b){
                _shell->state = LSH_WAIT_SPEC_KEY;
            }else if(ch == '\r' || ch == '\n'){   /* handle enter key */
                if(_shell->line_length == 0){
                    _shell->kprintf("\r\n");
                    _shell->kprintf(LSH_PROMPT);
                }else{
#if LSH_HISTORY_ENABLE
                    
                    lsh_push_history(_shell);
#endif
                    _shell->kprintf("\r\n");
                    lsh_exec(_shell,_shell->line,_shell->line_length);
                    _shell->kprintf(LSH_PROMPT);
                    for(i = 0;i<_shell->line_length;i++)
                        _shell->line[i] = '\0';
                    _shell->line_length = 0;
                    _shell->line_curpos = 0;
                    _shell->tab_count   = 0;
                    _shell->tab_old_cmd[0] = 0;
                }
            }else if (ch == 0x7f || ch == 0x08){   /* handle backspace key */
                if((_shell->line_length > 0)&&(_shell->line_curpos > 0)){
                    _shell->line_curpos = _shell->line_curpos - 1;
                    _shell->line_length = _shell->line_length - 1;
                    if(_shell->line_length > _shell->line_curpos)
                    {
                        for(i=_shell->line_curpos;i<_shell->line_length;i++)
                            _shell->line[i] = _shell->line[i+1];
                        _shell->line[i] = 0;
                        _shell->kprintf("\b%s  \b", &_shell->line[_shell->line_curpos]);
                        for(i=_shell->line_curpos;i<_shell->line_length+1;i++)
                            _shell->kprintf("\b");
                    }else{
                        _shell->line[_shell->line_curpos] = '\0';
                        _shell->kprintf("\b \b");
                    }
                    
                }
            }else if(ch == '\t'){   /* handle tab key */
                lsh_auto_complete(_shell,_shell->line);
            }else{      /* normal ch */
                if((_shell->line_length > _shell->line_curpos) && (_shell->line_length < LSH_STRING_MAX - 3))
                {
                    for(i=_shell->line_length;i>_shell->line_curpos;i--)
                        _shell->line[i] = _shell->line[i-1];
                    _shell->line[i] = ch;
                    _shell->kprintf("%s", &_shell->line[_shell->line_curpos]);
                    for (i = _shell->line_curpos; i < _shell->line_length; i++)
                        _shell->kprintf("\b");
                    _shell->line_length++;
                    _shell->line_curpos++;
                }else{
                    if((_shell->line_length < LSH_STRING_MAX - 2) && (_shell->line_curpos < LSH_STRING_MAX - 2)){
                        _shell->line[_shell->line_curpos] = ch;
                        _shell->kprintf("%c",ch);
                        _shell->line_curpos++;
                        _shell->line_length++;
                    }
                } 
            }
            break;
        case LSH_WAIT_SPEC_KEY:
            if(ch == 0x5b)
                _shell->state = LSH_WAIT_FUNC_KEY;
            break;
        case LSH_WAIT_FUNC_KEY:
            _shell->state = LSH_WAIT_CHAR;
            if (ch == 0x41) /* up key */
            {
#if    LSH_HISTORY_ENABLE
               lsh_history_move_back(_shell);
#endif          
            }
            else if (ch == 0x42) /* down key */
            {
#ifdef LSH_HISTORY_ENABLE
                lsh_history_move_forward(_shell);
#endif
            }
            else if (ch == 0x44) /* left key */
            {
                if(_shell->line_curpos > 0){
                    _shell->kprintf("\b");
                    _shell->line_curpos--;
                }
            }
            else if (ch == 0x43)  /* right key */
            {
                if(_shell->line_curpos < _shell->line_length){
                    _shell->kprintf("%c", _shell->line[_shell->line_curpos]);
                    _shell->line_curpos ++;
                }
            }
            break;
    }
    
    return -1;
}

void lsh_auto_complete(lsh *_shell,char* str)
{
    syscall *index = 0;
    syscall *samed = 0;
    unsigned char cmd_len = 0;
    unsigned char min_len = 0;
    unsigned char com_len = 0;
    unsigned char i,j;
    unsigned int count = 0;
  
	lsh_cmd_lock();

    if(_shell->tab_count == 0){
        for(index = _shell->lsh_cmd_list_begin;index < _shell->lsh_cmd_list_end;index++)
        {
            if (strncmp(&index->name[0], str, _shell->line_length) == 0){             
                if(count == 0){
                    samed = index;
                    min_len = strlen(samed->name);
                }else{
                    com_len = lsh_get_same_len(samed->name,index->name);
                    if(min_len > com_len)
                        min_len = com_len;
                }
                count++;
            }
        }
        if(count == 1){
            cmd_len = strlen(samed->name);
            if(_shell->line_length < cmd_len){
                _shell->kprintf("%s",&samed->name[_shell->line_length]);
                strncpy(_shell->line,samed->name,cmd_len);
                _shell->line_length = cmd_len;
                _shell->line_curpos = cmd_len;
            }
        }
        if(count > 1){
            _shell->tab_count++;
            for(i = _shell->line_length;i<min_len;i++){
                _shell->kprintf("%c",samed->name[i]);
                _shell->line[_shell->line_length] = samed->name[i];
                _shell->line_length++;
                _shell->line_curpos = _shell->line_length;
            }
            strncpy(_shell->tab_old_cmd,str,_shell->line_length);
        }
    }else if(_shell->tab_count == 1){
        _shell->tab_count = 0;
        if((strncmp(_shell->tab_old_cmd,str,_shell->line_length) == 0)&&(_shell->line_length == strlen(_shell->tab_old_cmd))){
            _shell->kprintf("\r\n");
            i = 0;
            for(index = _shell->lsh_cmd_list_begin;index < _shell->lsh_cmd_list_end;index++)
            {
                if (strncmp(&index->name[0], str, _shell->line_length) == 0){
                    _shell->kprintf("%s",index->name);
                    for(j = 0;j < (LSH_CMD_NAME_MAX-strlen(index->name)) + 1;j++)
                        _shell->kprintf(" ");
                    i++;
                    if((i % 5) == 0)
                        _shell->kprintf("\r\n");
                }
            }
            _shell->kprintf("\r\n%s%s",LSH_PROMPT,_shell->line);
        }
        _shell->tab_old_cmd[0] = '\0';
    }
	lsh_cmd_unlock();
}

cmd_func lsh_find_cmd(lsh *_shell,char* cmd)
{
    syscall *index  = 0;;
    lsh_cmd_lock();
    for(index = _shell->lsh_cmd_list_begin;index < _shell->lsh_cmd_list_end;index++)
    {
        if (strncmp(&index->name[0], cmd, strlen(index->name)) == 0){
			lsh_cmd_unlock();
            return index->cmd;
        }
    }
	lsh_cmd_unlock();
    return 0;
}

int lsh_get_same_len(const char *str1, const char *str2)
{
    int i;
    char len = strlen(str1);

    for(i = 0;;i++){
        if(str1[i] != str2[i])break;
    }
    return i;
}

int lsh_split(char* cmd, unsigned char length, char* argv[LSH_ARG_MAX])
{
    char *ptr;
    unsigned char position;
    unsigned char argc;

    ptr = cmd;
    position = 0; argc = 0;

    while (position < length)
    {
        /* strip bank and tab */
        while ((*ptr == ' ' || *ptr == '\t') && position < length)
        {
            *ptr = '\0';
            ptr ++; position ++;
        }
        if (position >= length) break;

        /* handle string */
        if (*ptr == '"')
        {
            ptr ++; position ++;
            argv[argc] = ptr; argc ++;

            /* skip this string */
            while (*ptr != '"' && position < length)
            {
                ptr ++; position ++;
            }
            if (position >= length) break;

            /* skip '"' */
            *ptr = '\0'; ptr ++; position ++;
        }
        else
        {
            argv[argc] = ptr;
            argc ++;
            while ((*ptr != ' ' && *ptr != '\t') && position < length)
            {
                ptr ++; position ++;
            }
            if (position >= length) break;
        }
    }

    return argc;
}

int lsh_exec_buildin_cmd(lsh *_shell,char* cmd,unsigned char len,int *ret)
{
    int argc;
    cmd_func fun;
    char *argv[LSH_ARG_MAX];
    
    memset(argv, 0x00, sizeof(argv));
    argc = lsh_split(cmd, len, argv);
    if(argc < 1)
        return -1;
    
    fun = lsh_find_cmd(_shell,argv[0]);
    if(fun == 0)return -2;
    
    *ret = fun(argc,argv);
    return 0;
}
int lsh_exec(lsh *_shell,char* cmd,unsigned char len)
{
    int ret;
    int cmd_ret;

    while(*cmd  == ' ' || *cmd == '\t'){
        cmd++;
        len--;
    }
    
    if (len == 0)
        return -1;

    ret = lsh_exec_buildin_cmd(_shell,cmd, len, &cmd_ret);
    if (ret == 0)
    {
        return cmd_ret;
    }else if(ret == -2){
        _shell->kprintf("lsh:command not found\r\n");
        return -2;
    }
    return -1;
}

int lsh_push_history(lsh *_shell)
{
    strncpy(_shell->history[_shell->history_wpos % LSH_HISTORY_DEPTH],_shell->line,LSH_STRING_MAX);
    _shell->history_wpos++;
    
    if(_shell->history_wpos > LSH_HISTORY_DEPTH * 1000){
       _shell->history_wpos -= LSH_HISTORY_DEPTH * 1000;
    }
    _shell->history_curpos = _shell->history_wpos;
    return 0;
}

int lsh_history_move_back(lsh *_shell)
{
    bool line_changed = false;
    if(_shell->history_wpos > LSH_HISTORY_DEPTH){
        if(_shell->history_curpos > (_shell->history_wpos - LSH_HISTORY_DEPTH )){
            _shell->history_curpos--;
            line_changed = true;
        }
    }else{
        if(_shell->history_curpos > 0){
            _shell->history_curpos--;
            line_changed = true;
        }
    }
    
    if(line_changed){
        strncpy(_shell->line,_shell->history[_shell->history_curpos % LSH_HISTORY_DEPTH],LSH_STRING_MAX);
        _shell->kprintf("\033[2K\r");
        _shell->kprintf("%s%s",LSH_PROMPT,_shell->line);
        _shell->line_length = strlen(_shell->line);
        if(_shell->line_length > LSH_STRING_MAX - 2){
            _shell->line_length = LSH_STRING_MAX - 2;
        }
        _shell->line_curpos = _shell->line_length;
    }
    return 0;
}

int lsh_history_move_forward(lsh *_shell)
{
    bool line_changed = false;
    if(_shell->history_curpos < _shell->history_wpos){
        _shell->history_curpos++;
        line_changed = true;
    }  
    
    if(line_changed){
        strncpy(_shell->line,_shell->history[_shell->history_curpos % LSH_HISTORY_DEPTH],LSH_STRING_MAX);
        _shell->kprintf("\033[2K\r");
        _shell->kprintf("%s%s",LSH_PROMPT,_shell->line);
        _shell->line_length = strlen(_shell->line);
        if(_shell->line_length > LSH_STRING_MAX - 2){
            _shell->line_length = LSH_STRING_MAX - 2;
        }
        _shell->line_curpos = _shell->line_length;
    }
    return 0;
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
