// litos/drivers/syscalls.c

#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <reent.h>
#include <stdint.h>

/* Forward declarations for newlib syscall stubs (MISRA 8.4) */
extern int _write(int file, const char *ptr, int len);
extern int _read(int file, char *ptr, int len);
extern int _close(int file);
extern int _fstat(int file, struct stat *st);
extern int _isatty(int file);
extern int _lseek(int file, int ptr, int dir);
extern int _kill(int pid, int sig);
extern int _getpid(void);
extern void *_sbrk(ptrdiff_t incr);
extern void _exit(int status);

extern int _write(int file, const char *ptr, int len)
{
    (void)file;
    (void)ptr;
    return len;
}

extern int _read(int file, char *ptr, int len)
{
    (void)file;
    (void)ptr;
    (void)len;
    return 0;
}

extern int _close(int file)
{
    (void)file;
    (void)file; /* explicitly reference parameter twice to suppress unused warning */
    return -1;
}

extern int _fstat(int file, struct stat *st)
{
    (void)file;
    st->st_mode = S_IFCHR;  /* return char device type */
    return 0;
}

extern int _isatty(int file)
{
    (void)file;
    return 1;
}

extern int _lseek(int file, int ptr, int dir)
{
    (void)file;
    (void)ptr;
    (void)dir;
    return 0;
}

extern int _kill(int pid, int sig)
{
    (void)pid;
    (void)sig;
    errno = EINVAL;
    return -1;
}

extern int _getpid(void)
{
    return 1;
}

/* Dummy _sbrk: disable heap, prevent newlib/malloc usage */
extern void *_sbrk(ptrdiff_t incr)
{
    (void)incr;
    errno = ENOMEM;
    /* cppcheck-suppress misra-c2012-11.6 */
    return (void *)(intptr_t)(-1);
}

extern void _exit(int status)
{
    (void)status;
    for (;;) {
        /* loop forever or trigger system reset */
    }
}
