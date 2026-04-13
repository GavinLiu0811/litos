#include "vfs.h"
#include <string.h>
#include "irq.h"
#include "ipc.h"

static struct vfs_mount_s g_vfs_mount_table[VFS_MAX_MOUNTS];
static struct vfs_file_s  g_vfs_fd_table[VFS_MAX_FD];
static mutex_t g_vfs_lock = NULL;

static void vfs_lock(void)
{
    if (g_vfs_lock != NULL) {
        lt_mutex_take(g_vfs_lock, 100);
    }
}

static void vfs_unlock(void)
{
    if (g_vfs_lock != NULL) {
        lt_mutex_release(g_vfs_lock);
    }
}

static int path_is_prefix(const char *prefix, const char *path)
{
    int n = strlen(prefix);
    if (strncmp(prefix, path, n) != 0) {
        return 0;
    }

    if (prefix[n - 1] == '/') {
        return 1;
    }

    return (path[n] == '\0' || path[n] == '/');
}

static struct vfs_mount_s *vfs_find_best_mount(const char *path)
{
    int i;
    int best_len = -1;
    struct vfs_mount_s *best = NULL;

    vfs_lock();
    for (i = 0; i < VFS_MAX_MOUNTS; i++) {
        if (!g_vfs_mount_table[i].used) {
            continue;
        }
        if (path_is_prefix(g_vfs_mount_table[i].path, path)) {
            int len = strlen(g_vfs_mount_table[i].path);
            if (len > best_len) {
                best_len = len;
                best = &g_vfs_mount_table[i];
            }
        }
    }
    vfs_unlock();

    return best;
}

static const char *vfs_get_relpath(struct vfs_mount_s *mnt, const char *path)
{
    const char *rel = path + strlen(mnt->path);

    if (*rel == '/') {
        rel++;
    }
    return rel;
}

static struct vfs_file_s *vfs_alloc_file(void)
{
    int i;
    struct vfs_file_s *file = NULL;

    vfs_lock();
    for (i = 0; i < VFS_MAX_FD; i++) {
        if (!g_vfs_fd_table[i].used) {
            memset(&g_vfs_fd_table[i], 0, sizeof(struct vfs_file_s));
            g_vfs_fd_table[i].used = 1;
            g_vfs_fd_table[i].fd = (uint8_t)i;
            file = &g_vfs_fd_table[i];
            break;
        }
    }
    vfs_unlock();

    return file;
}

static void vfs_free_file(struct vfs_file_s *file)
{
    if (!file) return;
    vfs_lock();
    memset(file, 0, sizeof(struct vfs_file_s));
    vfs_unlock();
}

static struct vfs_file_s *vfs_get_file(int32_t fd)
{
    if (fd < 0 || fd >= VFS_MAX_FD) {
        return NULL;
    }
    if (!g_vfs_fd_table[fd].used) {
        return NULL;
    }
    return &g_vfs_fd_table[fd];
}

void vfs_init(void)
{
    g_vfs_lock = lt_mutex_create();
    memset(g_vfs_mount_table, 0, sizeof(g_vfs_mount_table));
    memset(g_vfs_fd_table, 0, sizeof(g_vfs_fd_table));
}

int32_t vfs_mount(const char *path, const struct vfs_fs_s *fs, void *data)
{
    int i;

    if (!path || !fs || !fs->ops) {
        return VFS_EINVAL;
    }

    vfs_lock();
    for (i = 0; i < VFS_MAX_MOUNTS; i++) {
        if (g_vfs_mount_table[i].used && strcmp(g_vfs_mount_table[i].path, path) == 0) {
            vfs_unlock();
            return VFS_EBUSY;
        }
    }

    for (i = 0; i < VFS_MAX_MOUNTS; i++) {
        if (!g_vfs_mount_table[i].used) {
            memset(&g_vfs_mount_table[i], 0, sizeof(struct vfs_mount_s));
            g_vfs_mount_table[i].used = 1;
            strncpy(g_vfs_mount_table[i].path, path, VFS_PATH_MAX - 1);
            g_vfs_mount_table[i].fs = fs;
            g_vfs_mount_table[i].data = data;
            vfs_unlock();

            if (fs->ops->mount) {
                return fs->ops->mount(&g_vfs_mount_table[i], data);
            }
            return VFS_OK;
        }
    }
    vfs_unlock();

    return VFS_ENOSPC;
}

int32_t vfs_unmount(const char *path)
{
    int i;

    if (!path) return VFS_EINVAL;

    vfs_lock();
    for (i = 0; i < VFS_MAX_MOUNTS; i++) {
        if (g_vfs_mount_table[i].used && strcmp(g_vfs_mount_table[i].path, path) == 0) {
            struct vfs_mount_s *mnt = &g_vfs_mount_table[i];
            const struct vfs_fs_s *fs = mnt->fs;
            vfs_unlock();

            if (fs && fs->ops && fs->ops->unmount) {
                fs->ops->unmount(mnt);
            }

            vfs_lock();
            memset(mnt, 0, sizeof(struct vfs_mount_s));
            vfs_unlock();
            return VFS_OK;
        }
    }
    vfs_unlock();

    return VFS_ENOENT;
}

int32_t vfs_lookup(const char *path, struct vfs_node_s *out_node)
{
    struct vfs_mount_s *mnt;
    const char *relpath;

    if (!path || !out_node) {
        return VFS_EINVAL;
    }

    mnt = vfs_find_best_mount(path);
    if (!mnt) {
        return VFS_ENOENT;
    }

    relpath = vfs_get_relpath(mnt, path);

    if (!mnt->fs || !mnt->fs->ops || !mnt->fs->ops->lookup) {
        return VFS_ENOTSUP;
    }

    return mnt->fs->ops->lookup(mnt, relpath, out_node);
}

int32_t vfs_open(const char *path, uint16_t flags)
{
    struct vfs_file_s *file;
    int32_t ret;

    if (!path) {
        return VFS_EINVAL;
    }

    file = vfs_alloc_file();
    if (!file) {
        return VFS_ENOSPC;
    }

    ret = vfs_lookup(path, &file->node);
    if (ret != VFS_OK) {
        vfs_free_file(file);
        return ret;
    }

    file->flags = flags;
    file->pos = 0;

    if (file->node.ops && file->node.ops->open) {
        ret = file->node.ops->open(&file->node, file);
        if (ret != VFS_OK) {
            vfs_free_file(file);
            return ret;
        }
    }

    return file->fd;
}

int32_t vfs_close(int32_t fd)
{
    struct vfs_file_s *file = vfs_get_file(fd);
    int32_t ret = VFS_OK;

    if (!file) {
        return VFS_EBADF;
    }

    if (file->node.ops && file->node.ops->close) {
        ret = file->node.ops->close(file);
    }

    vfs_free_file(file);
    return ret;
}

int32_t vfs_read(int32_t fd, void *buf, int32_t size)
{
    struct vfs_file_s *file = vfs_get_file(fd);
    int32_t ret;

    if (!file) return VFS_EBADF;
    if (!file->node.ops || !file->node.ops->read) return VFS_ENOTSUP;

    ret = file->node.ops->read(file, buf, size);
    if (ret > 0) {
        file->pos += ret;
    }
    return ret;
}

int32_t vfs_write(int32_t fd, const void *buf, int32_t size)
{
    struct vfs_file_s *file = vfs_get_file(fd);
    int32_t ret;

    if (!file) return VFS_EBADF;
    if (!file->node.ops || !file->node.ops->write) return VFS_ENOTSUP;

    ret = file->node.ops->write(file, buf, size);
    if (ret > 0) {
        file->pos += ret;
    }
    return ret;
}

int32_t vfs_ioctl(int32_t fd, uint32_t cmd, void *arg)
{
    struct vfs_file_s *file = vfs_get_file(fd);

    if (!file) return VFS_EBADF;
    if (!file->node.ops || !file->node.ops->ioctl) return VFS_ENOTSUP;

    return file->node.ops->ioctl(file, cmd, arg);
}

int32_t vfs_lseek(int32_t fd, int32_t offset, int whence)
{
    struct vfs_file_s *file = vfs_get_file(fd);

    if (!file) return VFS_EBADF;

    switch (whence) {
    case 0: /* SEEK_SET */
        file->pos = offset;
        break;
    case 1: /* SEEK_CUR */
        file->pos += offset;
        break;
    case 2: /* SEEK_END */
        file->pos = file->node.size + offset;
        break;
    default:
        return VFS_EINVAL;
    }

    return (int32_t)file->pos;
}

int32_t vfs_readdir(const char *path, uint32_t index, struct vfs_dirent_s *dirent)
{
    struct vfs_node_s node;
    int32_t ret;

    if (!path || !dirent) return VFS_EINVAL;

    ret = vfs_lookup(path, &node);
    if (ret != VFS_OK) return ret;

    if (!node.ops || !node.ops->readdir) return VFS_ENOTSUP;

    return node.ops->readdir(&node, index, dirent);
}