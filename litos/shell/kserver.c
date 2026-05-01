/**
 * @file kserver.c
 * @brief 内核级格式化输出（vsprintf）实现
 *
 * 提供完整的 vsprintf 实现，包含整数、浮点数格式化输出。
 * 支持格式：%d, %i, %u, %x, %X, %o, %s, %c, %p, %f, %e, %E, %g, %G
 * 以及长度修饰符：l, ll, h, hh, z, t, j
 *
 * 本实现不依赖标准 C 库的 printf 家族函数，适用于 RTOS 内核环境。
 *
 * @author 自动生成（基于 NuttX vsprintf 逻辑精简）
 * @date    2025-01-01
 * @version 1.0
 *
 * ChangeLog:
 * - 2025-01-01: 初始版本
 */

#include "kserver.h"

#include <stdarg.h>
#include <stdbool.h>
#include <string.h>

#include "lib_dtoa_engine.h"

/** @brief 启用浮点格式化支持 */
#define CONFIG_LIBC_FLOATINGPOINT

/** @name 格式标志位定义
 * @{
 */
#define FL_ZFILL     0x0001  /**< 左补零 ('0' 标志) */
#define FL_PLUS      0x0002  /**< 总是显示正号 ('+' 标志) */
#define FL_SPACE     0x0004  /**< 正数前留空格 (' ' 标志) */
#define FL_LPAD      0x0008  /**< 左对齐 ('-' 标志) */
#define FL_ALT       0x0010  /**< 备用格式 ('#' 标志) */
#define FL_ARGNUMBER 0x0020  /**< 参数编号引用 */
#define FL_ASTERISK  0x0040  /**< 星号宽度/精度 */
#define FL_WIDTH     0x0080  /**< 已指定宽度 */
#define FL_PREC      0x0100  /**< 已指定精度 */
#define FL_LONG      0x0200  /**< long 修饰符 ('l') */
#define FL_SHORT     0x0400  /**< short 修饰符 ('h') */
#define FL_REPD_TYPE 0x0800  /**< 重复类型修饰符 ('ll', 'hh') */
#define FL_NEGATIVE  0x1000  /**< 数值为负数 */
/** @} */

/** @name 互斥标志 - 整数进制
 * @{
 */
#define FL_ALTUPP    0x2000  /**< 十六进制前缀大写 ('X') */
#define FL_ALTHEX    0x4000  /**< 十六进制前缀 ('0x') */
/** @} */

/** @name 互斥标志 - 浮点格式
 * @{
 */
#define FL_FLTUPP    0x2000  /**< 指数符号大写 ('E') */
#define FL_FLTEXP    0x4000  /**< 科学计数法格式 ('e') */
#define FL_FLTFIX    0x8000  /**< 定点格式 ('f') */
/** @} */

/** @name 参数类型枚举
 * @{
 */
#define TYPE_INT           1  /**< int 类型 */
#define TYPE_LONG          2  /**< long 类型 */
#define TYPE_LONG_LONG     3  /**< long long 类型 */
#define TYPE_DOUBLE        4  /**< double 类型 */
#define TYPE_CHAR_POINTER  5  /**< char* 类型 */
/** @} */

/** @name 整数转换辅助标志
 * @{
 */
#define XTOA_PREFIX 0x0100 /**< 添加八进制/十六进制前缀 */
#define XTOA_UPPER  0x0200 /**< 使用大写字母 */
/** @} */

/**
 * @brief 从格式字符串中读取下一个字符
 */
#define fmt_char(fmt) (*(fmt)++)

/** @brief 空字符串替代 */
static const char g_nullstring[] = "(null)";

/**
 * @struct stream_s
 * @brief 字符输出流结构
 *
 * 管理向缓冲区逐字符写入的流式上下文。
 */
struct stream_s {
    int8_t* addr;   /**< 缓冲区地址 */
    int32_t pos;    /**< 当前写入位置 */
    int32_t size;   /**< 缓冲区大小 */
};

/**
 * @struct arg
 * @brief 变参联合体
 *
 * 统一存储各类变参类型。
 */
struct arg {
    unsigned char type;  /**< 参数类型（TYPE_INT 等） */
    union {
        unsigned int u;                       /**< 无符号整数 */
        unsigned long ul;                     /**< 无符号 long */
#ifdef CONFIG_LIBC_LONG_LONG
        unsigned long long ull;               /**< 无符号 long long */
#endif
        double d;                             /**< 浮点数 */
        char* cp;                             /**< 字符串指针 */
    } value;
};

/**
 * @brief 初始化输出流
 *
 * @param[in,out] stream 流对象指针
 * @param[in,out] buf    输出缓冲区
 */
void stream_init(struct stream_s* stream, int8_t* buf)
{
    stream->addr = buf;
    stream->size = 1024;
    stream->pos = 0;
}

/**
 * @brief 向流写入一个字符
 *
 * @param[in,out] stream 流对象指针
 * @param[in]  c   待写入字符
 *
 * @retval 1 写入成功
 * @retval 0 缓冲区已满
 */
int32_t
stream_putc(struct stream_s* stream, int8_t c)
{
    if (stream->pos < (stream->size - 1)) {
        stream->addr[stream->pos++] = c;
        return 1;
    }

    return 0;
}

/**
 * @brief 无符号整数转字符串（逆序）
 *
 * 将无符号整数转换为指定进制的字符串表示，存储在缓冲区中。
 * 结果字符串是逆序的，调用方需自行反转。
 *
 * @param[in]  val   待转换的整数值
 * @param[out] str   输出缓冲区（至少 22 字节）
 * @param[in]  base  进制（10/8/16），可带 XTOA_UPPER 标志
 *
 * @return 字符串末尾指针（最后一个字符的下一个位置）
 */
#ifdef CONFIG_LIBC_LONG_LONG
char* __ultoa_invert(unsigned long long val, char* str, int base)
#else
char* __ultoa_invert(unsigned long val, char* str, int base)
#endif
{
    int upper = 0;

    if (base & XTOA_UPPER) {
        upper = 1;
        base &= ~XTOA_UPPER;
    }

    do {
        int v;

        v = val % base;
        val = val / base;

        if (v <= 9) {
            v += '0';
        } else {
            if (upper)
                v += 'A' - 10;
            else
                v += 'a' - 10;
        }

        *str++ = v;
    } while (val);

    return str;
}

/**
 * @brief 变参格式化输出（vsprintf）
 *
 * 核心格式化函数，将格式字符串与变参列表组合后输出到字符串缓冲区。
 * 支持完整的功能子集，包括宽度、精度、对齐、补零和各种类型。
 *
 * 支持的格式说明符格式：
 * %[flags][width][.precision][length]specifier
 *
 * flags: -, +, 空格, #, 0
 * length: h, hh, l, ll, z, t, j
 * specifier: d, i, u, o, x, X, c, s, p, f, e, E, g, G
 *
 * @param[out] str 输出缓冲区
 * @param[in]  fmt 格式化字符串
 * @param[in]  ap  变参列表（va_list）
 *
 * @return 写入缓冲区的字符总数（不含终止符）
 */
int32_t lt_vsprintf(int8_t* str, int8_t* fmt, va_list ap)
{
    unsigned char c; /* Holds a char from the format string */
    uint16_t flags;
    int width;
    int prec;
    union {
#if defined(CONFIG_LIBC_LONG_LONG) || (ULONG_MAX > 4294967295UL)
        unsigned char __buf[22]; /* Size for -1 in octal, without '\0' */
#else
        unsigned char __buf[11]; /* Size for -1 in octal, without '\0' */
#endif
#ifdef CONFIG_LIBC_FLOATINGPOINT
        struct dtoa_s __dtoa;
#endif
    } u;

    #define buf (u.__buf)        /**< 整数转换临时缓冲区别名 */
    #define _dtoa (u.__dtoa)     /**< 浮点转换结构体别名 */

    const char* pnt;
    size_t size;
    unsigned char len;
    int total_len = 0;

    struct stream_s stream;
    stream_init(&stream, str);

    for (;;) {
        /* ---- 逐字符扫描，直到遇到 '%' 或字符串结束 ---- */
        for (;;) {
            c = fmt_char(fmt);
            if (c == '\0') {
                goto ret;
            }

            if (c == '%') {
                c = fmt_char(fmt);
                if (c != '%') {
                    break;
                }
            }

            stream_putc(&stream, c);
        }

        flags = 0;
        width = 0;
        prec = 0;

        /* ---- 解析 flags, width, precision ---- */
        do {
            if (flags < FL_ASTERISK) {
                switch (c) {
                case '0':
                    flags |= FL_ZFILL;
                    continue;

                case '+':
                    flags |= FL_PLUS;

                    /* FALLTHROUGH */

                case ' ':
                    flags |= FL_SPACE;
                    continue;

                case '-':
                    flags |= FL_LPAD;
                    continue;

                case '#':
                    flags |= FL_ALT;
                    continue;
                }
            }

            if (flags < FL_LONG) {
                if (c >= '0' && c <= '9') {
                    c -= '0';
                    if ((flags & FL_PREC) != 0) {
                        prec = 10 * prec + c;
                        continue;
                    }

                    width = 10 * width + c;
                    flags |= FL_WIDTH;
                    continue;
                }

                if (c == '*') {
                    if ((flags & FL_PREC) != 0) {
                        prec = va_arg(ap, int);
                        if (prec < 0) {
                            prec = 0;
                        }
                    } else {
                        width = va_arg(ap, int);
                        flags |= FL_WIDTH;

                        if (width < 0) {
                            width = -width;
                            flags |= FL_LPAD;
                        }
                    }

                    continue;
                }

                if (c == '.') {
                    if ((flags & FL_PREC) != 0) {
                        goto ret;
                    }

                    flags |= FL_PREC;
                    continue;
                }
            }

            /* ---- 长度修饰符 'z', 't' ---- */

            if (c == 'z' || c == 't') {
                switch (sizeof(size_t)) {
                default:
                    continue;

                case sizeof(unsigned short):
                    c = 'h';
                    break;

                case sizeof(unsigned long):
                    c = 'l';
                    break;

#if defined(CONFIG_LIBC_LONG_LONG) && ULLONG_MAX != ULONG_MAX
                case sizeof(unsigned long long):
                    c = 'l';
                    flags |= FL_LONG;
                    flags &= ~FL_SHORT;
                    break;
#endif
                }
            }

            /* ---- 长度修饰符 'j' ---- */
            if (c == 'j') {
#ifdef CONFIG_LIBC_LONG_LONG
                flags |= FL_REPD_TYPE;
#endif
                flags |= FL_LONG;
                flags &= ~FL_SHORT;
                continue;
            }

            /* ---- 长度修饰符 'l', 'll' ---- */
            if (c == 'l') {
                if ((flags & FL_LONG) != 0) {
                    flags |= FL_REPD_TYPE;
                }

                flags |= FL_LONG;
                flags &= ~FL_SHORT;
                continue;
            }

            /* ---- 长度修饰符 'h', 'hh' ---- */
            if (c == 'h') {
                if ((flags & FL_SHORT) != 0) {
                    flags |= FL_REPD_TYPE;
                }

                flags |= FL_SHORT;
                flags &= ~FL_LONG;
                continue;
            }

            break;
        } while ((c = fmt_char(fmt)) != 0);

        /* ---- 特殊类型 '%p' ---- */
        if (c == 'p') {
            flags &= ~(FL_LONG | FL_REPD_TYPE);

#ifdef CONFIG_LIBC_LONG_LONG
            if (sizeof(void*) == sizeof(unsigned long long)) {
                flags |= (FL_LONG | FL_REPD_TYPE);
            } else
#endif
                if (sizeof(void*) == sizeof(unsigned long)) {
                flags |= FL_LONG;
            }
        }

        /* ============ 浮点数格式化 ============ */
#ifdef CONFIG_LIBC_FLOATINGPOINT
        if (c >= 'E' && c <= 'G') {
            flags |= FL_FLTUPP;
            c += 'e' - 'E';
            goto flt_oper;
        } else if (c >= 'e' && c <= 'g') {
            double value;
            int exp;
            int n;
            uint8_t sign;
            uint8_t ndigs;
            uint8_t ndecimal;

            flags &= ~FL_FLTUPP;

        flt_oper:
            ndigs = 0;
            if ((flags & FL_PREC) == 0) {
                prec = 6;
            }

            flags &= ~(FL_FLTEXP | FL_FLTFIX);

            if (c == 'e') {
                ndigs = prec + 1;
                ndecimal = 0;
                flags |= FL_FLTEXP;
            } else if (c == 'f') {
                ndigs = DTOA_MAX_DIG;
                ndecimal = prec;
                flags |= FL_FLTFIX;
            } else {
                ndigs = prec;
                ndecimal = 0;
            }

            if (ndigs > DTOA_MAX_DIG) {
                ndigs = DTOA_MAX_DIG;
            }

            value = va_arg(ap, double);
            ndigs = __dtoa_engine(value, &_dtoa, ndigs, ndecimal);
            exp = _dtoa.exp;

            /* 确定符号 */
            sign = 0;
            if ((_dtoa.flags & DTOA_MINUS) && !(_dtoa.flags & DTOA_NAN)) {
                sign = '-';
            } else if ((flags & FL_PLUS) != 0) {
                sign = '+';
            } else if ((flags & FL_SPACE) != 0) {
                sign = ' ';
            }

            /* 处理 NaN/Inf */
            if (_dtoa.flags & (DTOA_NAN | DTOA_INF)) {
                const char* p;

                ndigs = sign ? 4 : 3;
                if (width > ndigs) {
                    width -= ndigs;
                    if ((flags & FL_LPAD) == 0) {
                        do {
                            stream_putc(&stream, ' ');
                        } while (--width);
                    }
                } else {
                    width = 0;
                }

                if (sign) {
                    stream_putc(&stream, sign);
                }

                p = "inf";
                if (_dtoa.flags & DTOA_NAN) {
                    p = "nan";
                }

                while ((ndigs = *p) != 0) {
                    if ((flags & FL_FLTUPP) != 0) {
                        ndigs += 'I' - 'i';
                    }
                    stream_putc(&stream, ndigs);
                    p++;
                }

                goto tail;
            }

            /* %g 格式处理 */
            if ((flags & (FL_FLTEXP | FL_FLTFIX)) == 0) {
                prec = ndigs;
                while (ndigs > 0 && _dtoa.digits[ndigs - 1] == '0') {
                    ndigs--;
                }

                if (-4 <= exp && exp < prec) {
                    flags |= FL_FLTFIX;
                    if (exp < 0 || ndigs > exp) {
                        prec = ndigs - (exp + 1);
                    } else {
                        prec = 0;
                    }
                } else {
                    prec = ndigs - 1;
                }
            }

            /* 计算输出宽度 */
            if ((flags & FL_FLTFIX) != 0) {
                n = (exp > 0 ? exp + 1 : 1);
            } else {
                n = 5;
            }

            if (sign != 0) {
                n += 1;
            }
            if (prec != 0) {
                n += prec + 1;
            } else if ((flags & FL_ALT) != 0) {
                n += 1;
            }
            width = width > n ? width - n : 0;

            /* 输出填充和符号 */
            if ((flags & (FL_LPAD | FL_ZFILL)) == 0) {
                while (width) {
                    stream_putc(&stream, ' ');
                    width--;
                }
            }
            if (sign != 0) {
                stream_putc(&stream, sign);
            }
            if ((flags & FL_LPAD) == 0) {
                while (width) {
                    stream_putc(&stream, '0');
                    width--;
                }
            }

            /* 定点格式 ('%f') */
            if ((flags & FL_FLTFIX) != 0) {
                char out;
                n = exp > 0 ? exp : 0;
                do {
                    if (n == -1) {
                        stream_putc(&stream, '.');
                    }
                    if (0 <= exp - n && exp - n < ndigs) {
                        out = _dtoa.digits[exp - n];
                    } else {
                        out = '0';
                    }
                    if (--n < -prec) {
                        if ((flags & FL_ALT) != 0 && n == -1) {
                            stream_putc(&stream, '.');
                        }
                        break;
                    }
                    stream_putc(&stream, out);
                } while (1);

                if (n == exp && (_dtoa.digits[0] > '5' || (_dtoa.digits[0] == '5' && !(_dtoa.flags & DTOA_CARRY)))) {
                    out = '1';
                }
                stream_putc(&stream, out);
            }
            /* 科学计数法格式 ('%e') */
            else {
                if (_dtoa.digits[0] != '1') {
                    _dtoa.flags &= ~DTOA_CARRY;
                }
                stream_putc(&stream, _dtoa.digits[0]);
                if (prec > 0) {
                    uint8_t pos;
                    stream_putc(&stream, '.');
                    for (pos = 1; pos < 1 + prec; pos++) {
                        stream_putc(&stream, pos < ndigs ? _dtoa.digits[pos] : '0');
                    }
                } else if ((flags & FL_ALT) != 0) {
                    stream_putc(&stream, '.');
                }

                stream_putc(&stream, flags & FL_FLTUPP ? 'E' : 'e');
                ndigs = '+';
                if (exp < 0 || (exp == 0 && (_dtoa.flags & DTOA_CARRY) != 0)) {
                    exp = -exp;
                    ndigs = '-';
                }
                stream_putc(&stream, ndigs);
                for (ndigs = '0'; exp >= 10; exp -= 10) {
                    ndigs += 1;
                }
                stream_putc(&stream, ndigs);
                stream_putc(&stream, '0' + exp);
            }

            goto tail;
        }

#else /* !CONFIG_LIBC_FLOATINGPOINT */
        if ((c >= 'E' && c <= 'G') || (c >= 'e' && c <= 'g')) {
            va_arg(ap, double);
            pnt = "*float*";
            size = sizeof("*float*") - 1;
            goto str_lpad;
        }
#endif

        /* ============ 字符串 '%s' / 字符 '%c' ============ */
        switch (c) {
        case 'c':
            buf[0] = va_arg(ap, int);
            pnt = (char*)buf;
            size = 1;
            goto str_lpad;

        case 's':
        case 'S':
            pnt = va_arg(ap, char*);
            if (pnt == NULL) {
                pnt = g_nullstring;
            }

            size = strnlen(pnt, (flags & FL_PREC) ? prec : ~0);

        str_lpad:
            if ((flags & FL_LPAD) == 0) {
                while (size < width) {
                    stream_putc(&stream, ' ');
                    width--;
                }
            }

            while (size) {
                stream_putc(&stream, *pnt++);
                if (width != 0) {
                    width -= 1;
                }

                size -= 1;
            }

            goto tail;
        }

        /* ============ 有符号整数 '%d', '%i' ============ */
        if (c == 'd' || c == 'i') {
#ifndef CONFIG_LIBC_LONG_LONG
            long x;
#else
            long long x;

            if ((flags & FL_LONG) != 0 && (flags & FL_REPD_TYPE) != 0) {
                x = va_arg(ap, long long);
            } else
#endif
            if ((flags & FL_LONG) != 0) {
                x = va_arg(ap, long);
            } else {
                x = va_arg(ap, int);
                if ((flags & FL_SHORT) != 0) {
                    if ((flags & FL_REPD_TYPE) == 0) {
                        x = (short)x;
                    } else {
                        x = (signed char)x;
                    }
                }
            }

            flags &= ~(FL_NEGATIVE | FL_ALT);
            if (x < 0) {
                x = -x;
                flags |= FL_NEGATIVE;
            }

            if ((flags & FL_PREC) != 0 && prec == 0 && x == 0) {
                c = 0;
            } else {
                c = __ultoa_invert(x, (char*)buf, 10) - (char*)buf;
            }
        }
        /* ============ 无符号整数 '%u', '%o', '%x', '%X' ============ */
        else {
            int base;
#ifndef CONFIG_LIBC_LONG_LONG
            unsigned long x;
#else
            unsigned long long x;

            if ((flags & FL_LONG) != 0 && (flags & FL_REPD_TYPE) != 0) {
                x = va_arg(ap, unsigned long long);
            } else
#endif
            if ((flags & FL_LONG) != 0) {
                x = va_arg(ap, unsigned long);
            } else {
                x = va_arg(ap, unsigned int);
                if ((flags & FL_SHORT) != 0) {
                    if ((flags & FL_REPD_TYPE) == 0) {
                        x = (unsigned short)x;
                    } else {
                        x = (unsigned char)x;
                    }
                }
            }

            flags &= ~(FL_PLUS | FL_SPACE);

            switch (c) {
            case 'u':
                flags &= ~FL_ALT;
                base = 10;
                break;

            case 'o':
                base = 8;
                break;

            case 'p':
                flags |= FL_ALT;

                /* no break */

            case 'x':
                if ((flags & FL_ALT) != 0) {
                    flags |= FL_ALTHEX;
                }

                base = 16;
                break;

            case 'X':
                if ((flags & FL_ALT) != 0) {
                    flags |= (FL_ALTHEX | FL_ALTUPP);
                }

                base = 16 | XTOA_UPPER;
                break;

            default:
                stream_putc(&stream, '%');
                stream_putc(&stream, c);
                continue;
            }

            if ((flags & FL_PREC) != 0 && prec == 0 && x == 0) {
                c = 0;
            } else {
                c = __ultoa_invert(x, (char*)buf, base) - (char*)buf;
            }

            flags &= ~FL_NEGATIVE;
        }

        /* ============ 整数输出（填充、前缀、数字） ============ */
        len = c;

        if ((flags & FL_PREC) != 0) {
            flags &= ~FL_ZFILL;
            if (len < prec) {
                len = prec;
                if ((flags & FL_ALT) != 0 && (flags & FL_ALTHEX) == 0) {
                    flags &= ~FL_ALT;
                }
            }
        }

        if ((flags & FL_ALT) != 0) {
            if (buf[c - 1] == '0') {
                flags &= ~(FL_ALT | FL_ALTHEX | FL_ALTUPP);
            } else {
                len += 1;
                if ((flags & FL_ALTHEX) != 0) {
                    len += 1;
                }
            }
        } else if ((flags & (FL_NEGATIVE | FL_PLUS | FL_SPACE)) != 0) {
            len += 1;
        }

        if ((flags & FL_LPAD) == 0) {
            if ((flags & FL_ZFILL) != 0) {
                prec = c;
                if (len < width) {
                    prec += width - len;
                    len = width;
                }
            }

            while (len < width) {
                stream_putc(&stream, ' ');
                len++;
            }
        }

        width = (len < width) ? width - len : 0;

        /* 输出前缀 */
        if ((flags & FL_ALT) != 0) {
            stream_putc(&stream, '0');
            if ((flags & FL_ALTHEX) != 0) {
                stream_putc(&stream, flags & FL_ALTUPP ? 'X' : 'x');
            }
        } else if ((flags & (FL_NEGATIVE | FL_PLUS | FL_SPACE)) != 0) {
            unsigned char z = ' ';
            if ((flags & FL_PLUS) != 0) {
                z = '+';
            }

            if ((flags & FL_NEGATIVE) != 0) {
                z = '-';
            }
            stream_putc(&stream, z);
        }

        /* 精度补零 */
        while (prec > c) {
            stream_putc(&stream, '0');
            prec--;
        }

        /* 输出数字（逆序→正序） */
        while (c) {
            stream_putc(&stream, buf[--c]);
        }

    tail:
        /* 右填充 */
        while (width) {
            stream_putc(&stream, ' ');
            width--;
        }
    }

ret:
    /* 返回写入的总字符数 */
    return stream.pos;
}
