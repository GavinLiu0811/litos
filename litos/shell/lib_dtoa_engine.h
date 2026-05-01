/**
 * @file lib_dtoa_engine.h
 * @brief 浮点数转十进制字符串引擎头文件
 *
 * 提供将 double 类型浮点数转换为十进制数字串的核心数据结构和函数声明。
 * 基于 Keith Packard 的 dtoa 引擎，精简适配于嵌入式环境（NuttX/LiteOS）。
 *
 * @note 本文件定义了 DTOA_MAX_DIG（等于 DBL_DIG，即 double 的有效数字位数），
 *       以及运行时所需的缩放因子和舍入因子常量表。
 *
 * @author Keith Packard（原始作者），移植适配
 * @date    2025-01-01
 * @version 1.0
 *
 * ChangeLog:
 * - 2025-01-01: 初始版本（移植自 NuttX）
 */

/****************************************************************************
 * libs/libc/stdio/lib_dtoa_engine.h
 *
 *   Copyright © 2018, Keith Packard
 *   All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in
 *    the documentation and/or other materials provided with the
 *    distribution.
 * 3. Neither the name NuttX nor the names of its contributors may be
 *    used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS
 * OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
 * AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
 * ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 ****************************************************************************/

#ifndef __LIBS_LIBC_STDIO_LIB_DTOA_ENGINE_H
#define __LIBS_LIBC_STDIO_LIB_DTOA_ENGINE_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <float.h>
#include <stdint.h>

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/** @brief 双精度浮点数的最大有效数字位数 */
#define DTOA_MAX_DIG DBL_DIG

/** @name 浮点数状态标志
 * @{
 */
#define DTOA_MINUS 1   /**< 负数 */
#define DTOA_ZERO  2   /**< 零值 */
#define DTOA_INF   4   /**< 无穷大 */
#define DTOA_NAN   8   /**< 非数字 (NaN) */
#define DTOA_CARRY 16  /**< 进位到最高位 */
/** @} */

/**
 * @name 放大/缩小因子数量推导
 *
 * 根据 DBL_MAX_10_EXP 和 DBL_MIN_10_EXP 的值，
 * 编译时确定 g_dtoa_scale_up[] 和 g_dtoa_scale_down[] 数组的元素个数。
 * @{
 */
#if DBL_MAX_10_EXP >= 1 && DBL_MAX_10_EXP < 2
#define DTOA_SCALE_UP_NUM 1
#endif
#if DBL_MAX_10_EXP >= 2 && DBL_MAX_10_EXP < 4
#define DTOA_SCALE_UP_NUM 2
#endif
#if DBL_MAX_10_EXP >= 4 && DBL_MAX_10_EXP < 8
#define DTOA_SCALE_UP_NUM 3
#endif
#if DBL_MAX_10_EXP >= 8 && DBL_MAX_10_EXP < 16
#define DTOA_SCALE_UP_NUM 4
#endif
#if DBL_MAX_10_EXP >= 16 && DBL_MAX_10_EXP < 32
#define DTOA_SCALE_UP_NUM 5
#endif
#if DBL_MAX_10_EXP >= 32 && DBL_MAX_10_EXP < 64
#define DTOA_SCALE_UP_NUM 6
#endif
#if DBL_MAX_10_EXP >= 64 && DBL_MAX_10_EXP < 128
#define DTOA_SCALE_UP_NUM 7
#endif
#if DBL_MAX_10_EXP >= 128 && DBL_MAX_10_EXP < 256
#define DTOA_SCALE_UP_NUM 8
#endif
#if DBL_MAX_10_EXP >= 256 && DBL_MAX_10_EXP < 512
#define DTOA_SCALE_UP_NUM 9
#endif
#if DBL_MAX_10_EXP >= 512 && DBL_MAX_10_EXP < 1024
#define DTOA_SCALE_UP_NUM 10
#endif
#if DBL_MAX_10_EXP >= 1024 && DBL_MAX_10_EXP < 2048
#define DTOA_SCALE_UP_NUM 11
#endif
#if DBL_MAX_10_EXP >= 2048 && DBL_MAX_10_EXP < 4096
#define DTOA_SCALE_UP_NUM 12
#endif
#if DBL_MAX_10_EXP >= 4096 && DBL_MAX_10_EXP < 8192
#define DTOA_SCALE_UP_NUM 13
#endif
#if DBL_MAX_10_EXP >= 8192 && DBL_MAX_10_EXP < 16384
#define DTOA_SCALE_UP_NUM 14
#endif
#if DBL_MAX_10_EXP >= 16384 && DBL_MAX_10_EXP < 32768
#define DTOA_SCALE_UP_NUM 15
#endif
#if DBL_MAX_10_EXP >= 32768 && DBL_MAX_10_EXP < 65536
#define DTOA_SCALE_UP_NUM 16
#endif
#if DBL_MAX_10_EXP >= 65536 && DBL_MAX_10_EXP < 131072
#define DTOA_SCALE_UP_NUM 17
#endif

#if DBL_MIN_10_EXP <= -1 && DBL_MIN_10_EXP > -2
#define DTOA_SCALE_DOWN_NUM 1
#endif
#if DBL_MIN_10_EXP <= -2 && DBL_MIN_10_EXP > -4
#define DTOA_SCALE_DOWN_NUM 2
#endif
#if DBL_MIN_10_EXP <= -4 && DBL_MIN_10_EXP > -8
#define DTOA_SCALE_DOWN_NUM 3
#endif
#if DBL_MIN_10_EXP <= -8 && DBL_MIN_10_EXP > -16
#define DTOA_SCALE_DOWN_NUM 4
#endif
#if DBL_MIN_10_EXP <= -16 && DBL_MIN_10_EXP > -32
#define DTOA_SCALE_DOWN_NUM 5
#endif
#if DBL_MIN_10_EXP <= -32 && DBL_MIN_10_EXP > -64
#define DTOA_SCALE_DOWN_NUM 6
#endif
#if DBL_MIN_10_EXP <= -64 && DBL_MIN_10_EXP > -128
#define DTOA_SCALE_DOWN_NUM 7
#endif
#if DBL_MIN_10_EXP <= -128 && DBL_MIN_10_EXP > -256
#define DTOA_SCALE_DOWN_NUM 8
#endif
#if DBL_MIN_10_EXP <= -256 && DBL_MIN_10_EXP > -512
#define DTOA_SCALE_DOWN_NUM 9
#endif
#if DBL_MIN_10_EXP <= -512 && DBL_MIN_10_EXP > -1024
#define DTOA_SCALE_DOWN_NUM 10
#endif
#if DBL_MIN_10_EXP <= -1024 && DBL_MIN_10_EXP > -2048
#define DTOA_SCALE_DOWN_NUM 11
#endif
#if DBL_MIN_10_EXP <= -2048 && DBL_MIN_10_EXP > -4096
#define DTOA_SCALE_DOWN_NUM 12
#endif
#if DBL_MIN_10_EXP <= -4096 && DBL_MIN_10_EXP > -8192
#define DTOA_SCALE_DOWN_NUM 13
#endif
#if DBL_MIN_10_EXP <= -8192 && DBL_MIN_10_EXP > -16384
#define DTOA_SCALE_DOWN_NUM 14
#endif
#if DBL_MIN_10_EXP <= -16384 && DBL_MIN_10_EXP > -32768
#define DTOA_SCALE_DOWN_NUM 15
#endif
#if DBL_MIN_10_EXP <= -32768 && DBL_MIN_10_EXP > -65536
#define DTOA_SCALE_DOWN_NUM 16
#endif
#if DBL_MIN_10_EXP <= -65536 && DBL_MIN_10_EXP > -131072
#define DTOA_SCALE_DOWN_NUM 17
#endif
/** @} */

/** @brief 舍入表元素个数（等于 DBL_DIG + 1） */
#define DTOA_ROUND_NUM (DBL_DIG + 1)

/****************************************************************************
 * Public Types
 ****************************************************************************/

/**
 * @struct dtoa_s
 * @brief 浮点数转十进制结果结构体
 *
 * 存储浮点数转换后的指数、标志位和数字串。
 */
struct dtoa_s {
    int32_t exp;                          /**< 十进制指数（10^exp） */
    uint8_t flags;                        /**< 状态标志（DTOA_MINUS 等） */
    char digits[DTOA_MAX_DIG + 1];        /**< 十进制数字串（不含小数点） */
};

/****************************************************************************
 * Public Data
 ****************************************************************************/

/** @brief 放大因子表（10^(2^i)） */
extern const double g_dtoa_scale_up[];

/** @brief 缩小因子表（10^(-2^i)） */
extern const double g_dtoa_scale_down[];

/** @brief 四舍五入因子表（5 * 10^(DBL_DIG-i)） */
extern const double g_dtoa_round[];

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/**
 * @brief 浮点数转十进制核心引擎
 *
 * 将 double 值转换为十进制数字串，同时计算指数和状态标志。
 * 转换过程中通过缩放因子将数值归一化到 [10^DBL_DIG, 10^(DBL_DIG+1)) 范围，
 * 再进行舍入和数字提取。
 *
 * @param[in]  x            待转换的双精度浮点数
 * @param[out] dtoa         输出结构体（包含数字串、指数、标志）
 * @param[in]  max_digits   最大有效数字位数（不得超过 DTOA_MAX_DIG）
 * @param[in]  max_decimals 最大小数位数（0 表示不限制）
 *
 * @return 实际有效数字位数
 */
int __dtoa_engine(double x, struct dtoa_s* dtoa, int max_digits,
    int max_decimals);

#endif /* __LIBS_LIBC_STDIO_LIB_DTOA_ENGINE_H */
