#include "kserver.h"

#include <stdarg.h>
#include <stdbool.h>
#include <string.h>

#include "lib_dtoa_engine.h"

#define CONFIG_LIBC_FLOATINGPOINT

#define FL_ZFILL 0x0001
#define FL_PLUS 0x0002
#define FL_SPACE 0x0004
#define FL_LPAD 0x0008
#define FL_ALT 0x0010

#define FL_ARGNUMBER 0x0020
#define FL_ASTERISK 0x0040

#define FL_WIDTH 0x0080
#define FL_PREC 0x0100

#define FL_LONG 0x0200
#define FL_SHORT 0x0400
#define FL_REPD_TYPE 0x0800

#define FL_NEGATIVE 0x1000

/* The next 2 groups are Exclusive Or */

#define FL_ALTUPP 0x2000
#define FL_ALTHEX 0x4000

#define FL_FLTUPP 0x2000
#define FL_FLTEXP 0x4000
#define FL_FLTFIX 0x8000

#define TYPE_INT 1
#define TYPE_LONG 2
#define TYPE_LONG_LONG 3
#define TYPE_DOUBLE 4
#define TYPE_CHAR_POINTER 5

#define XTOA_PREFIX 0x0100 /* Put prefix for octal or hex */
#define XTOA_UPPER 0x0200 /* Use upper case letters */

#define fmt_char(fmt) (*(fmt)++)


static const char g_nullstring[] = "(null)";

struct stream_s {
    int8_t* addr;
    int32_t pos;
    int32_t size;
};

struct arg {
    unsigned char type;
    union {
        unsigned int u;
        unsigned long ul;
#ifdef CONFIG_LIBC_LONG_LONG
        unsigned long long ull;
#endif
        double d;
        char* cp;
    } value;
};

void stream_init(struct stream_s* stream, int8_t* buf)
{
    stream->addr = buf;
    stream->size = 1024;
    stream->pos = 0;
}

int32_t
stream_putc(struct stream_s* stream, int8_t c)
{
    if (stream->pos < (stream->size - 1)) {
        stream->addr[stream->pos++] = c;
        return 1;
    }

    return 0;
}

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

    #define buf (u.__buf)
    #define _dtoa (u.__dtoa)

    const char* pnt;
    size_t size;
    unsigned char len;
    int total_len = 0;

    struct stream_s stream;
    stream_init(&stream, str);

    for (;;) {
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

            /* Note: On NuttX, ptrdiff_t == intptr_t == ssize_t. */

            if (c == 'z' || c == 't') {
                switch (sizeof(size_t)) {
                    /* The only known cases that the default will be hit are
             * (1) the eZ80 which has sizeof(size_t) = 3 which is the
             * same as the sizeof(int).  And (2) if
             * CONFIG_LIBC_LONG_LONG
             * is not enabled and sizeof(size_t) is equal to
             * sizeof(unsigned long long).  This latter case is an
             * error.
             */

                default:
                    continue; /* Treat as integer with no size qualifier. */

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

            if (c == 'j') {
                /* Same as long long if available. Otherwise, long. */

#ifdef CONFIG_LIBC_LONG_LONG
                flags |= FL_REPD_TYPE;
#endif
                flags |= FL_LONG;
                flags &= ~FL_SHORT;
                continue;
            }

            if (c == 'l') {
                if ((flags & FL_LONG) != 0) {
                    flags |= FL_REPD_TYPE;
                }

                flags |= FL_LONG;
                flags &= ~FL_SHORT;
                continue;
            }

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

        /* Only a format character is valid.  */

#if 'F' != 'E' + 1 || 'G' != 'F' + 1 || 'f' != 'e' + 1 || 'g' != 'f' + 1
#error
#endif

        if (c == 'p') {
            /* Determine size of pointer and set flags accordingly */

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

#ifdef CONFIG_LIBC_FLOATINGPOINT
        if (c >= 'E' && c <= 'G') {
            flags |= FL_FLTUPP;
            c += 'e' - 'E';
            goto flt_oper;
        } else if (c >= 'e' && c <= 'g') {
            double value;
            int exp; /* Exponent of master decimal digit */
            int n;
            uint8_t sign; /* Sign character (or 0) */
            uint8_t ndigs; /* Number of digits to convert */
            uint8_t ndecimal; /* Digits after decimal (for 'f' format), 0 if
                         * no limit */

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

            sign = 0;
            if ((_dtoa.flags & DTOA_MINUS) && !(_dtoa.flags & DTOA_NAN)) {
                sign = '-';
            } else if ((flags & FL_PLUS) != 0) {
                sign = '+';
            } else if ((flags & FL_SPACE) != 0) {
                sign = ' ';
            }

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

#if ('I' - 'i' != 'N' - 'n') || ('I' - 'i' != 'F' - 'f') || ('I' - 'i' != 'A' - 'a')
#error
#endif
                while ((ndigs = *p) != 0) {
                    if ((flags & FL_FLTUPP) != 0) {
                        ndigs += 'I' - 'i';
                    }
                    stream_putc(&stream, ndigs);
                    p++;
                }

                goto tail;
            }

            if ((flags & (FL_FLTEXP | FL_FLTFIX)) == 0) {
                /* 'g(G)' format */

                prec = ndigs;

                /* Remove trailing zeros */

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
                    /* Limit displayed precision to available precision */

                    prec = ndigs - 1;
                }
            }

            /* Conversion result length, width := free space length */

            if ((flags & FL_FLTFIX) != 0) {
                n = (exp > 0 ? exp + 1 : 1);
            } else {
                n = 5; /* 1e+00 */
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

            /* Output before first digit */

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

            if ((flags & FL_FLTFIX) != 0) {
                /* 'f' format */

                char out;

                /* At this point, we should have exp exponent of leftmost digit
         * in _dtoa.digits ndigs number of buffer digits to print prec
         * number of digits after decimal In the loop, 'n' walks over
         * the exponent value
         */

                n = exp > 0 ? exp : 0; /* Exponent of left digit */
                do {
                    /* Insert decimal point at correct place */

                    if (n == -1) {
                        stream_putc(&stream, '.');
                    }

                    /* Pull digits from buffer when in-range, otherwise use 0 */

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
            } else {
                /* 'e(E)' format
         *
         * Mantissa
         */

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

                /* Exponent */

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
        } else {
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

        while (prec > c) {
            stream_putc(&stream, '0');
            prec--;
        }

        while (c) {
            stream_putc(&stream, buf[--c]);
        }

    tail:

        /* Tail is possible.  */

        while (width) {
            stream_putc(&stream, ' ');
            width--;
        }
    }

ret:

    return stream.pos;
}