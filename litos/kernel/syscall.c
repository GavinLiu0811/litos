/**
 * @file    syscall.c
 * @brief   newlib 系统调用桩函数，适配无操作系统的裸机环境
 * @author  LITOS Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - 2025-01-01  initial version
 *
 * @details 提供 newlib C 库所需的底层系统调用桩实现。
 *          大部分函数为最小化实现以保证链接通过，
 *          _sbrk() 返回错误以禁止 newlib 动态内存分配。
 */
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <reent.h>
#include <stdint.h>

/* newlib syscall 桩函数前向声明，满足 MISRA 8.4 要求 */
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

/**
 * @brief  向文件描述符写入数据（桩函数）
 * @param  file  文件描述符
 * @param  ptr   数据缓冲区
 * @param  len   数据长度
 * @return 实际写入的字节数（当前返回 len，假装写入成功）
 */
extern int _write(int file, const char *ptr, int len)
{
    (void)file;
    (void)ptr;
    return len;
}

/**
 * @brief  从文件描述符读取数据（桩函数）
 * @param  file  文件描述符
 * @param  ptr   数据缓冲区
 * @param  len   缓冲区长度
 * @return 实际读取的字节数（当前返回 0，表示无数据）
 */
extern int _read(int file, char *ptr, int len)
{
    (void)file;
    (void)ptr;
    (void)len;
    return 0;
}

/**
 * @brief  关闭文件描述符（桩函数）
 * @param  file  文件描述符
 * @return 0：成功，-1：失败（当前始终返回 -1）
 */
extern int _close(int file)
{
    (void)file;
    (void)file; /* 故意引用两次以消除未使用警告 */
    return -1;
}

/**
 * @brief  获取文件状态信息（桩函数）
 * @param  file  文件描述符
 * @param  st    文件状态结构体指针
 * @return 0：成功
 * @note   将文件类型设为字符设备（S_IFCHR）
 */
extern int _fstat(int file, struct stat *st)
{
    (void)file;
    st->st_mode = S_IFCHR;  /* 返回字符设备类型 */
    return 0;
}

/**
 * @brief  检查文件描述符是否关联到终端（桩函数）
 * @param  file  文件描述符
 * @return 1：是终端（始终返回 1）
 */
extern int _isatty(int file)
{
    (void)file;
    return 1;
}

/**
 * @brief  设置文件读写位置（桩函数）
 * @param  file  文件描述符
 * @param  ptr   偏移量
 * @param  dir   起始位置（SEEK_SET/SEEK_CUR/SEEK_END）
 * @return 新的文件位置（始终返回 0）
 */
extern int _lseek(int file, int ptr, int dir)
{
    (void)file;
    (void)ptr;
    (void)dir;
    return 0;
}

/**
 * @brief  发送信号到进程（桩函数）
 * @param  pid  进程 ID
 * @param  sig  信号编号
 * @return 0：成功，-1：失败（当前始终返回 -1，设 errno 为 EINVAL）
 */
extern int _kill(int pid, int sig)
{
    (void)pid;
    (void)sig;
    errno = EINVAL;
    return -1;
}

/**
 * @brief  获取当前进程 ID（桩函数）
 * @return 进程 ID（始终返回 1）
 */
extern int _getpid(void)
{
    return 1;
}

/**
 * @brief  调整程序堆空间（桩函数，禁用动态内存分配）
 * @param  incr  需要调整的字节数
 * @return 失败时返回 (void*)-1 并设置 errno 为 ENOMEM
 * @note   该桩函数禁用了 newlib 的 malloc 动态内存分配，
 *         系统中应使用 lt_malloc/lt_free 替代
 */
extern void *_sbrk(ptrdiff_t incr)
{
    (void)incr;
    errno = ENOMEM;
    /* cppcheck-suppress misra-c2012-11.6 */
    return (void *)(intptr_t)(-1);
}

/**
 * @brief  终止当前进程（桩函数）
 * @param  status  退出状态码
 * @note   进入死循环，不会返回
 */
extern void _exit(int status)
{
    (void)status;
    for (;;) {
        /* 死循环，或在此处触发系统复位 */
    }
}
