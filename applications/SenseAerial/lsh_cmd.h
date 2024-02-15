/*
 * @file          gash_cmd.h
 * @author        Gavin Liu
 * @version       v0.1
 *
 * Change Logs:
 * Date           Author       Notes
 * 2015-09-09     Gavin Liu    the first version
 */

#ifndef _LSH_CMD_H_
#define _LSH_CMD_H_

#include "lsh.h"

#if LSH_ENABLE
extern syscall cmd_list[];
extern syscall* cmd_list_begin;
extern syscall* cmd_list_end;
void lsh_puts(char* str, unsigned int len);
void lsh_printf(const char* fmt, ...);
void lt_lsh_main(void* parameter);

#endif

#define LSH_ENABLE_PILINK  1

#endif
