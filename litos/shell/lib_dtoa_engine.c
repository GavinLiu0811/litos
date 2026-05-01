/**
 * @file lib_dtoa_engine.c
 * @brief 浮点数转十进制核心引擎实现
 *
 * 实现了 __dtoa_engine() 函数，将 double 浮点数转换为十进制数字串。
 * 算法核心思想：
 * 1. 通过二分查找方式的缩放，将数值归一化到 [10^DBL_DIG, 10^(DBL_DIG+1))
 * 2. 添加舍入因子后转换为 64 位整数
 * 3. 逐位提取十进制数字
 *
 * @note 支持 ±0、±inf、NaN 等特殊值处理。
 *       支持限制小数位数（max_decimals 参数）。
 *
 * @author Keith Packard（原始作者），移植适配
 * @date    2025-01-01
 * @version 1.0
 *
 * ChangeLog:
 * - 2025-01-01: 初始版本（移植自 NuttX）
 */

/****************************************************************************
 * libs/libc/stdio/lib_dtoa_engine.c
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

#include <math.h>

#include "lib_dtoa_engine.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/**
 * @brief 构造 10^DBL_DIG 的浮点值
 *
 * 利用 CPP 的字符串拼接和宏展开，将 DBL_DIG 的值连接到 "1e" 后面。
 * 例如 DBL_DIG=15 → MIN_MANT = 1e15
 */
#define PASTE(a) 1e##a
#define SUBSTITUTE(a) PASTE(a)

/** @brief 规范化范围下限：10^DBL_DIG */
#define MIN_MANT (SUBSTITUTE(DBL_DIG))

/** @brief 规范化范围上限：10 * 10^DBL_DIG */
#define MAX_MANT (10.0 * MIN_MANT)

/** @brief MIN_MANT 的整数形式，用于数字提取 */
#define MIN_MANT_INT ((uint64_t)MIN_MANT)

/** @brief MIN_MANT 的十进制指数值 */
#define MIN_MANT_EXP DBL_DIG

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/**
 * @brief 浮点数转十进制核心引擎
 *
 * 将 double 值转换为十进制数字串。实现步骤：
 *
 * 1. 处理符号和特殊值（±0、±inf、NaN）
 * 2. 通过查表二分缩放，将数值归一到 [MIN_MANT, MAX_MANT)
 * 3. 如果限制小数位数，调整 max_digits
 * 4. 添加舍入因子，处理溢出进位
 * 5. 转换为 64 位整数，逐位提取十进制数字
 *
 * @param[in]  x            待转换的双精度浮点数
 * @param[out] dtoa         输出结构体（包含数字串、指数、标志）
 * @param[in]  max_digits   最大有效数字位数
 * @param[in]  max_decimals 最大小数位数（0 表示不限制）
 *
 * @return 实际产生的有效数字位数
 */
int __dtoa_engine(double x, struct dtoa_s* dtoa, int max_digits,
    int max_decimals)
{
    int32_t exp = 0;
    uint8_t flags = 0;
    int i;

    /* ---- 处理负数 ---- */
    if (__builtin_signbit(x)) {
        flags |= DTOA_MINUS;
        x = -x;
    }

    /* ---- 处理特殊值 ---- */
    if (x == 0) {
        flags |= DTOA_ZERO;
        for (i = 0; i < max_digits; i++)
            dtoa->digits[i] = '0';
    } else if (isnan(x)) {
        flags |= DTOA_NAN;
    } else if (isinf(x)) {
        flags |= DTOA_INF;
    } else {
        double y;

        exp = MIN_MANT_EXP;

        /* ---- 归一化：将 x 调整到 [MIN_MANT, MAX_MANT) 范围 ---- */

        if (x < MIN_MANT) {
            /* x 太小，乘以放大因子 */
            for (i = DTOA_SCALE_UP_NUM - 1; i >= 0; i--) {
                y = x * g_dtoa_scale_up[i];
                if (y < MAX_MANT) {
                    x = y;
                    exp -= (1 << i);
                }
            }
        } else {
            /* x 太大，乘以缩小因子 */
            for (i = DTOA_SCALE_DOWN_NUM - 1; i >= 0; i--) {
                y = x * g_dtoa_scale_down[i];
                if (y >= MIN_MANT) {
                    x = y;
                    exp += (1 << i);
                }
            }
        }

        /* ---- 限制小数位数 ---- */
        if (max_decimals != 0) {
            max_digits = MIN(max_digits, max_decimals + MAX(exp + 1, 1));
        }

        /* ---- 四舍五入 ---- */
        x = x + g_dtoa_round[max_digits];

        /* 检测进位溢出 */
        if (x >= MAX_MANT) {
            x /= 10.0;
            exp++;
        }

        /* ---- 提取十进制数字 ---- */
        uint64_t mant = (uint64_t)x;
        uint64_t decimal = MIN_MANT_INT;

        for (i = 0; i < max_digits; i++) {
            dtoa->digits[i] = mant / decimal + '0';
            mant %= decimal;
            decimal /= 10;
        }
    }

    dtoa->digits[max_digits] = '\0';
    dtoa->flags = flags;
    dtoa->exp = exp;
    return max_digits;
}
