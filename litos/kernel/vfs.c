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
        (void)lt_mutex_take(g_vfs_lock, 100U);
    }
}

static void vfs_unlock(void)
{
    if (g_vfs_lock != NULL) {
        (void)lt_mutex_release(g_vfs_lock);
    }
}

static int path_is_prefix(const char *prefix, const char *path)
{
    int n = (int)strlen(prefix);
    int ret = 0;

    if (strncmp(prefix, path, (size_t)n) != 0) {
        ret = 0;
    } else if (prefix[n - 1] == '/') {
        ret = 1;
    } else if ((path[n] == '\0') || (path[n] == '/')) {
        ret = 1;
    } else {
        ret = 0;
    }
    return ret;
}

static struct vfs_mount_s *vfs_find_best_mount(const char *path)
{
    int i;
    int best_len = -1;
    struct vfs_mount_s *best = NULL;

    vfs_lock();
    for (i = 0; i < VFS_MAX_MOUNTS; i = i + 1) {
        if (g_vfs_mount_table[i].used != 0U) {
            if (path_is_prefix(g_vfs_mount_table[i].path, path) != 0) {
                int len = (int)strlen(g_vfs_mount_table[i].path);
                if (len > best_len) {
                    best_len = len;
                    best = &g_vfs_mount_table[i];
                }
            }
        }
    }
    vfs_unlock();

    return best;
}

static const char *vfs_get_relpath(struct vfs_mount_s *mnt, const char *path)
{
    size_t prefix_len = strlen(mnt->path);
    const char *rel = &path[prefix_len];

    if (*rel == '/') {
        rel = &rel[1U];
    }
    return rel;
}

static struct vfs_file_s *vfs_alloc_file(void)
{
    int i;
    struct vfs_file_s *file = NULL;

    vfs_lock();
    for (i = 0; i < VFS_MAX_FD; i = i + 1) {
        if (g_vfs_fd_table[i].used == 0U) {
            (void)memset(&g_vfs_fd_table[i], 0, sizeof(struct vfs_file_s));
            g_vfs_fd_table[i].used = 1U;
            g_vfs_fd_table[i].fd = (uint8_t)(i);
            file = &g_vfs_fd_table[i];
            break;
        }
    }
    vfs_unlock();

    return file;
}

static void vfs_free_file(struct vfs_file_s *file)
{
    if (file != NULL) {
        vfs_lock();
        (void)memset(file, 0, sizeof(struct vfs_file_s));
        vfs_unlock();
    }
}

static struct vfs_file_s *vfs_get_file(int32_t fd)
{
    struct vfs_file_s *file = NULL;

    if ((fd >= (int32_t)0) && (fd < (int32_t)VFS_MAX_FD)) {
        if (g_vfs_fd_table[fd].used != 0U) {
            file = &g_vfs_fd_table[fd];
        }
    }
    return file;
}

/*  vfs core functions  */

extern void vfs_init(void)
{
    g_vfs_lock = lt_mutex_create();
    (void)memset(g_vfs_mount_table, (int)0, sizeof(g_vfs_mount_table));
    (void)memset(g_vfs_fd_table, (int)0, sizeof(g_vfs_fd_table));
}

extern int32_t vfs_mount(const char *path, const struct vfs_fs_s *fs, void *data)
{
    int32_t ret = VFS_EINVAL;
    bool found = false;
    int i;

    if ((path != NULL) && (fs != NULL) && (fs->ops != NULL)) {
        vfs_lock();
        /* check if already mounted */
        for (i = 0; (i < VFS_MAX_MOUNTS) && (found == false); i = i + 1) {
            if ((g_vfs_mount_table[i].used != 0U) && (strcmp(g_vfs_mount_table[i].path, path) == 0)) {
                ret = VFS_EBUSY;
                found = true;
            }
        }

        if (found == false) {
            /* find free slot */
            for (i = 0; (i < VFS_MAX_MOUNTS) && (found == false); i = i + 1) {
                if (g_vfs_mount_table[i].used == 0U) {
                    (void)memset(&g_vfs_mount_table[i], 0, sizeof(struct vfs_mount_s));
                    g_vfs_mount_table[i].used = 1U;
                    (void)strncpy(g_vfs_mount_table[i].path, path, ((uint16_t)VFS_PATH_MAX - 1U));
                    g_vfs_mount_table[i].fs = fs;
                    g_vfs_mount_table[i].data = data;

                    if (fs->ops->mount != NULL) {
                        ret = fs->ops->mount(&g_vfs_mount_table[i], data);
                    } else {
                        ret = VFS_OK;
                    }
                    found = true;
                }
            }
            if (found == false) {
                ret = VFS_ENOSPC;
            }
        }
        vfs_unlock();
    }
    return ret;
}

extern int32_t vfs_unmount(const char *path)
{
    int32_t ret = VFS_EINVAL;
    struct vfs_mount_s *mnt = NULL;
    const struct vfs_fs_s *fs = NULL;
    bool found = false;
    int i;

    if (path != NULL) {
        vfs_lock();
        for (i = 0; (i < VFS_MAX_MOUNTS) && (found == false); i = i + 1) {
            if ((g_vfs_mount_table[i].used != 0U) && (strcmp(g_vfs_mount_table[i].path, path) == 0)) {
                mnt = &g_vfs_mount_table[i];
                fs = mnt->fs;
                found = true;
            }
        }

        if (found == true) {
            vfs_unlock();

            if ((fs != NULL) && (fs->ops != NULL) && (fs->ops->unmount != NULL)) {
                fs->ops->unmount(mnt);
            }

            vfs_lock();
            (void)memset(mnt, 0, sizeof(struct vfs_mount_s));
            ret = VFS_OK;
        } else {
            ret = VFS_ENOENT;
        }
        vfs_unlock();
    }
    return ret;
}

extern int32_t vfs_lookup(const char *path, struct vfs_node_s *out_node)
{
    int32_t ret;
    struct vfs_mount_s *mnt;
    const char *relpath;

    if ((path == NULL) || (out_node == NULL)) {
        ret = VFS_EINVAL;
    } else {
        mnt = vfs_find_best_mount(path);
        if (mnt == NULL) {
            ret = VFS_ENOENT;
        } else if ((mnt->fs == NULL) || (mnt->fs->ops == NULL) || (mnt->fs->ops->lookup == NULL)) {
            ret = VFS_ENOTSUP;
        } else {
            relpath = vfs_get_relpath(mnt, path);
            ret = mnt->fs->ops->lookup(mnt, relpath, out_node);
        }
    }
    return ret;
}

extern int32_t vfs_open(const char *path, uint16_t flags)
{
    int32_t ret;
    struct vfs_file_s *file;
    struct vfs_node_s node;

    if (path == NULL) {
        ret = VFS_EINVAL;
    } else {
        ret = vfs_lookup(path, &node);
        if (ret == VFS_OK) {
            file = vfs_alloc_file();
            if (file == NULL) {
                ret = VFS_ENOSPC;
            } else {
                file->node = node;
                file->flags = flags;
                file->pos = 0U;

                if ((file->node.ops != NULL) && (file->node.ops->open != NULL)) {
                    ret = file->node.ops->open(&file->node, file);
                    if (ret != VFS_OK) {
                        vfs_free_file(file);
                    }
                }

                if (ret == VFS_OK) {
                    ret = (int32_t)file->fd;
                }
            }
        }
    }
    return ret;
}

extern int32_t vfs_close(int32_t fd)
{
    int32_t ret;
    struct vfs_file_s *file = vfs_get_file(fd);

    if (file == NULL) {
        ret = VFS_EBADF;
    } else {
        if ((file->node.ops != NULL) && (file->node.ops->close != NULL)) {
            ret = file->node.ops->close(file);
        } else {
            ret = VFS_OK;
        }
        vfs_free_file(file);
    }
    return ret;
}

extern int32_t vfs_read(int32_t fd, void *buf, int32_t size)
{
    int32_t ret;
    struct vfs_file_s *file = vfs_get_file(fd);

    if (file == NULL) {
        ret = VFS_EBADF;
    } else if ((file->node.ops == NULL) || (file->node.ops->read == NULL)) {
        ret = VFS_ENOTSUP;
    } else {
        ret = file->node.ops->read(file, buf, size);
        if (ret > (int32_t)0) {
            file->pos = file->pos + (uint32_t)ret;
        }
    }
    return ret;
}

extern int32_t vfs_write(int32_t fd, const void *buf, int32_t size)
{
    int32_t ret;
    struct vfs_file_s *file = vfs_get_file(fd);

    if (file == NULL) {
        ret = VFS_EBADF;
    } else if ((file->node.ops == NULL) || (file->node.ops->write == NULL)) {
        ret = VFS_ENOTSUP;
    } else {
        ret = file->node.ops->write(file, buf, size);
        if (ret > (int32_t)0) {
            file->pos = file->pos + (uint32_t)ret;
        }
    }
    return ret;
}

extern int32_t vfs_ioctl(int32_t fd, uint32_t cmd, void *arg)
{
    int32_t ret;
    struct vfs_file_s *file = vfs_get_file(fd);

    if (file == NULL) {
        ret = VFS_EBADF;
    } else if ((file->node.ops == NULL) || (file->node.ops->ioctl == NULL)) {
        ret = VFS_ENOTSUP;
    } else {
        ret = file->node.ops->ioctl(file, cmd, arg);
    }
    return ret;
}

extern int32_t vfs_lseek(int32_t fd, int32_t offset, int whence)
{
    int32_t ret;
    struct vfs_file_s *file = vfs_get_file(fd);

    if (file == NULL) {
        ret = VFS_EBADF;
    } else {
        switch (whence) {
        case 0: /* SEEK_SET */
            file->pos = (uint32_t)offset;
            break;
        case 1: /* SEEK_CUR */
            file->pos = file->pos + (uint32_t)offset;
            break;
        case 2: /* SEEK_END */
        {
            int32_t pos_int = (int32_t)(file->node.size) + offset;
            file->pos = (uint32_t)pos_int;
            break;
        }
        default:
            ret = VFS_EINVAL;
            break;
        }
        if (file != NULL) {
            ret = (int32_t)file->pos;
        }
    }
    return ret;
}

extern int32_t vfs_readdir(const char *path, uint32_t index, struct vfs_dirent_s *dirent)
{
    int32_t ret;
    struct vfs_node_s node;

    if ((path == NULL) || (dirent == NULL)) {
        ret = VFS_EINVAL;
    } else {
        ret = vfs_lookup(path, &node);
        if (ret == VFS_OK) {
            if ((node.ops == NULL) || (node.ops->readdir == NULL)) {
                ret = VFS_ENOTSUP;
            } else {
                ret = node.ops->readdir(&node, index, dirent);
            }
        }
    }
    return ret;
}
