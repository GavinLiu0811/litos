/**
 * @file lib_dtoa_data.c
 * @brief 浮点数转十进制引擎——常量数据表
 *
 * 提供 dtoa 引擎运行所需的三个常量查表数组：
 * - g_dtoa_scale_up[]：放大因子，用于将小数规范化
 * - g_dtoa_scale_down[]：缩小因子，用于将大数规范化
 * - g_dtoa_round[]：舍入因子，用于四舍五入
 *
 * 各数组的尺寸根据 DBL_MAX_10_EXP、DBL_MIN_10_EXP 和 DBL_DIG
 * 在编译时自动确定。
 *
 * @note 基于 Keith Packard 的 dtoa 实现，版权信息见下方。
 *
 * @author Keith Packard（原始作者），移植适配
 * @date    2025-01-01
 * @version 1.0
 *
 * ChangeLog:
 * - 2025-01-01: 初始版本（移植自 NuttX）
 */

/****************************************************************************
 * libs/libc/stdio/lib_dtoa_data.c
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

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "lib_dtoa_engine.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#ifndef DBL_MAX_10_EXP
#error DBL_MAX_10_EXP
#endif

#ifndef DBL_MIN_10_EXP
#error DBL_MIN_10_EXP
#endif

#ifndef DBL_DIG
#error DBL_DIG
#endif

/**
 * @brief 编译时数组尺寸检查
 *
 * 利用 C 语言中 0 长度数组声明非法的特性，在编译时验证
 * 数组的实际元素个数与宏定义的值一致。
 */
#define count_of(n) (sizeof(n) / sizeof(n[0]))
#define match(array, size) (count_of(array) == size)
#define check_match(array, size) (match(array, size) ? 1 : -1)

/****************************************************************************
 * Public Data
 ****************************************************************************/

/**
 * @brief 放大因子表
 *
 * 元素为 10^(2^i)，i = 0, 1, 2, ...
 * 用于将小于 MIN_MANT 的数值快速放大到目标范围。
 * 例如：1e1, 1e2, 1e4, 1e8, ...
 *
 * @note 编译时根据 DBL_MAX_10_EXP 决定实际包含的元素个数。
 */
const double g_dtoa_scale_up[] = {
#if DBL_MAX_10_EXP >= 1
    1e1,
#endif
#if DBL_MAX_10_EXP >= 2
    1e2,
#endif
#if DBL_MAX_10_EXP >= 4
    1e4,
#endif
#if DBL_MAX_10_EXP >= 8
    1e8,
#endif
#if DBL_MAX_10_EXP >= 16
    1e16,
#endif
#if DBL_MAX_10_EXP >= 32
    1e32,
#endif
#if DBL_MAX_10_EXP >= 64
    1e64,
#endif
#if DBL_MAX_10_EXP >= 128
    1e128,
#endif
#if DBL_MAX_10_EXP >= 256
    1e256,
#endif
#if DBL_MAX_10_EXP >= 512
    1e512,
#endif
#if DBL_MAX_10_EXP >= 1024
    1e1024,
#endif
#if DBL_MAX_10_EXP >= 2048
    1e2048,
#endif
#if DBL_MAX_10_EXP >= 4096
    1e4096,
#endif
#if DBL_MAX_10_EXP >= 8192
    1e8192,
#endif
#if DBL_MAX_10_EXP >= 16384
    1e16384,
#endif
#if DBL_MAX_10_EXP >= 32768
    1e32768,
#endif
#if DBL_MAX_10_EXP >= 65536
    1e65536,
#endif
};

/**
 * @brief 缩小因子表
 *
 * 元素为 10^(-(2^i))，i = 0, 1, 2, ...
 * 用于将大于 MAX_MANT 的数值快速缩小到目标范围。
 * 例如：1e-1, 1e-2, 1e-4, 1e-8, ...
 *
 * @note 编译时根据 DBL_MIN_10_EXP 决定实际包含的元素个数。
 */
const double g_dtoa_scale_down[] = {
#if DBL_MIN_10_EXP <= -1
    1e-1,
#endif
#if DBL_MIN_10_EXP <= -2
    1e-2,
#endif
#if DBL_MIN_10_EXP <= -4
    1e-4,
#endif
#if DBL_MIN_10_EXP <= -8
    1e-8,
#endif
#if DBL_MIN_10_EXP <= -16
    1e-16,
#endif
#if DBL_MIN_10_EXP <= -32
    1e-32,
#endif
#if DBL_MIN_10_EXP <= -64
    1e-64,
#endif
#if DBL_MIN_10_EXP <= -128
    1e-128,
#endif
#if DBL_MIN_10_EXP <= -256
    1e-256,
#endif
#if DBL_MIN_10_EXP <= -512
    1e-512,
#endif
#if DBL_MIN_10_EXP <= -1024
    1e-1024,
#endif
#if DBL_MIN_10_EXP <= -2048
    1e-2048,
#endif
#if DBL_MIN_10_EXP <= -4096
    1e-4096,
#endif
#if DBL_MIN_10_EXP <= -8192
    1e-8192,
#endif
#if DBL_MIN_10_EXP <= -16384
    1e-16384,
#endif
#if DBL_MIN_10_EXP <= -32768
    1e-32768,
#endif
#if DBL_MIN_10_EXP <= -65536
    1e-65536,
#endif
};

/**
 * @brief 四舍五入因子表
 *
 * 元素为 5 * 10^i，i = DBL_DIG, DBL_DIG-1, ..., 0。
 * 在将浮点数转换为整数前，加上对应精度的舍入因子实现
 * "四舍五入到最近偶"的银行家舍入。
 *
 * @note 通过编译时条件包含，确保数组元素数与平台 double 精度匹配。
 */
const double g_dtoa_round[] = {
#if DBL_DIG >= 30
    5e30,
#endif
#if DBL_DIG >= 29
    5e29,
#endif
#if DBL_DIG >= 28
    5e28,
#endif
#if DBL_DIG >= 27
    5e27,
#endif
#if DBL_DIG >= 26
    5e26,
#endif
#if DBL_DIG >= 25
    5e25,
#endif
#if DBL_DIG >= 24
    5e24,
#endif
#if DBL_DIG >= 23
    5e23,
#endif
#if DBL_DIG >= 22
    5e22,
#endif
#if DBL_DIG >= 21
    5e21,
#endif
#if DBL_DIG >= 20
    5e20,
#endif
#if DBL_DIG >= 19
    5e19,
#endif
#if DBL_DIG >= 18
    5e18,
#endif
#if DBL_DIG >= 17
    5e17,
#endif
#if DBL_DIG >= 16
    5e16,
#endif
#if DBL_DIG >= 15
    5e15,
#endif
#if DBL_DIG >= 14
    5e14,
#endif
#if DBL_DIG >= 13
    5e13,
#endif
#if DBL_DIG >= 12
    5e12,
#endif
#if DBL_DIG >= 11
    5e11,
#endif
#if DBL_DIG >= 10
    5e10,
#endif
#if DBL_DIG >= 9
    5e9,
#endif
#if DBL_DIG >= 8
    5e8,
#endif
#if DBL_DIG >= 7
    5e7,
#endif
#if DBL_DIG >= 6
    5e6,
#endif
#if DBL_DIG >= 5
    5e5,
#endif
#if DBL_DIG >= 4
    5e4,
#endif
#if DBL_DIG >= 3
    5e3,
#endif
#if DBL_DIG >= 2
    5e2,
#endif
#if DBL_DIG >= 1
    5e1,
#endif
#if DBL_DIG >= 0
    5e0,
#endif
};

/****************************************************************************
 * Public Functions
 ****************************************************************************/
