#ifndef _VFS_H_
#define _VFS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>

#define VFS_PATH_MAX            128
#define VFS_NAME_MAX            32
#define VFS_MAX_FD              32
#define VFS_MAX_MOUNTS          8

/* node type */
#define VFS_NODE_FILE           1
#define VFS_NODE_DIR            2
#define VFS_NODE_DEV            3

/* open flags: directly reuse your device flags if wanted */
#ifndef VFS_O_RDONLY
#define VFS_O_RDONLY            0x0001
#define VFS_O_WRONLY            0x0002
#define VFS_O_RDWR              0x0003
#define VFS_O_APPEND            0x0010
#define VFS_O_TRUNC             0x0020
#define VFS_O_CREAT             0x0040
#endif

/* error code */
#define VFS_OK                  0
#define VFS_EINVAL             -1
#define VFS_ENOENT             -2
#define VFS_ENOSPC             -3
#define VFS_ENODEV             -4
#define VFS_EBUSY              -5
#define VFS_EIO                -6
#define VFS_ENOTSUP            -7
#define VFS_EBADF              -8
#define VFS_ENOMEM             -9

struct vfs_node_s;
struct vfs_file_s;
struct vfs_mount_s;
struct vfs_fs_s;
struct vfs_dirent_s;

struct vfs_node_ops_s {
    int32_t (*open)(struct vfs_node_s *node, struct vfs_file_s *file);
    int32_t (*close)(struct vfs_file_s *file);
    int32_t (*read)(struct vfs_file_s *file, void *buf, int32_t size);
    int32_t (*write)(struct vfs_file_s *file, const void *buf, int32_t size);
    int32_t (*ioctl)(struct vfs_file_s *file, uint32_t cmd, void *arg);
    int32_t (*readdir)(struct vfs_node_s *dir, uint32_t index, struct vfs_dirent_s *dirent);
};

struct vfs_fs_ops_s {
    int32_t (*mount)(struct vfs_mount_s *mnt, void *data);
    int32_t (*unmount)(struct vfs_mount_s *mnt);
    int32_t (*lookup)(struct vfs_mount_s *mnt, const char *relpath, struct vfs_node_s *out_node);
    int32_t (*get_root)(struct vfs_mount_s *mnt, struct vfs_node_s *out_node);
};

struct vfs_fs_s {
    const char *name;
    const struct vfs_fs_ops_s *ops;
};

struct vfs_node_s {
    char name[VFS_NAME_MAX];
    uint8_t type;
    const struct vfs_node_ops_s *ops;
    struct vfs_mount_s *mount;
    void *data;              /* device ptr / fs private inode ptr */
    uint32_t size;
    uint32_t flags;
};

struct vfs_file_s {
    uint8_t used;
    uint8_t fd;
    uint16_t flags;
    uint32_t pos;
    struct vfs_node_s node;
    void *private_data;
};

struct vfs_mount_s {
    uint8_t used;
    char path[VFS_PATH_MAX];
    const struct vfs_fs_s *fs;
    void *data;              /* fs instance private data */
};

struct vfs_dirent_s	 {
    char name[VFS_NAME_MAX];
    uint8_t type;
};

void    vfs_init(void);
int32_t vfs_mount(const char *path, const struct vfs_fs_s *fs, void *data);
int32_t vfs_unmount(const char *path);

int32_t vfs_open(const char *path, uint16_t flags);
int32_t vfs_close(int32_t fd);
int32_t vfs_read(int32_t fd, void *buf, int32_t size);
int32_t vfs_write(int32_t fd, const void *buf, int32_t size);
int32_t vfs_ioctl(int32_t fd, uint32_t cmd, void *arg);
int32_t vfs_lseek(int32_t fd, int32_t offset, int whence);

int32_t vfs_lookup(const char *path, struct vfs_node_s *out_node);
int32_t vfs_readdir(const char *path, uint32_t index, struct vfs_dirent_s *dirent);

#ifdef __cplusplus
}
#endif

#endif