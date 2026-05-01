/**
 * @file kserver.h
 * @brief 内核级格式化输出服务头文件
 *
 * 提供内核空间使用的 vsprintf 函数声明，支持整数和浮点数格式化。
 *
 * @author 自动生成
 * @date    2025-01-01
 * @version 1.0
 *
 * ChangeLog:
 * - 2025-01-01: 初始版本
 */

#ifndef _KSERVER_H_
#define _KSERVER_H_

#include <litos.h>
#include <stdarg.h>

/**
 * @brief 格式化字符串（内核版本）
 *
 * 与标准 vsprintf 功能类似，支持 %d, %u, %x, %s, %c, %f, %e, %g 等格式，
 * 但不依赖标准 C 库，适用于内核/RTOS 环境。
 *
 * @param[out] str 输出缓冲区
 * @param[in]  fmt 格式化字符串
 * @param[in]  ap  变参列表
 *
 * @return 写入缓冲区的字符总数
 */
int32_t lt_vsprintf(int8_t* str, int8_t* fmt, va_list ap);

#endif
