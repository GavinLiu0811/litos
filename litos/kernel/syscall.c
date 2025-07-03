// litos/drivers/syscalls.c

#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>

int _write(int file, const char *ptr, int len) {
    return len;
}

int _read(int file, char *ptr, int len) {
    return 0;
}

int _close(int file) {
    return -1;
}

int _fstat(int file, struct stat *st) {
    st->st_mode = S_IFCHR;  // 返回字符设备类型
    return 0;
}

int _isatty(int file) {
    return 1;
}

int _lseek(int file, int ptr, int dir) {
    return 0;
}

int _kill(int pid, int sig) {
    errno = EINVAL;
    return -1;
}

int _getpid(void) {
    return 1;
}

// Dummy _sbrk: 禁用 heap，防止 newlib/malloc 使用
void* _sbrk(ptrdiff_t incr) {
    errno = ENOMEM;
    return (void*)-1;
}

void _exit(int status) {
    while (1) {
        // 或者直接触发系统重启
    }
}