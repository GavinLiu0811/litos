/**
  ******************************************************************************
  * @file    vfs.c                                                              *
  * @author  Gavin Liu                                                          *
  * @version V1.0.0                                                             *
  * @date    01-May-2026                                                        *
  * @brief   Implementation of the Virtual File System layer                    *
  *                                                                             *
  * Provides mount management, file descriptor allocation, path resolution,     *
  * and dispatch to filesystem-specific operations.                             *
  *                                                                             *
  * ChangeLog:                                                                  *
  *            1. create file                      @ 01-May-2026 by Gavin Liu   *
  *                                                                             *
  ******************************************************************************/

#include "vfs.h"
#include <string.h>
#include "irq.h"
#include "ipc.h"

/** @brief Global mount table, indexed by slot */
static struct vfs_mount_s g_vfs_mount_table[VFS_MAX_MOUNTS];
/** @brief Global file descriptor table */
static struct vfs_file_s  g_vfs_fd_table[VFS_MAX_FD];
/** @brief Mutex protecting global VFS data structures */
static mutex_t g_vfs_lock = NULL;

/**
 * @brief  Acquire the global VFS lock
 * @param  none
 * @retval void
 */
static void vfs_lock(void)
{
    if (g_vfs_lock != NULL) {
        (void)lt_mutex_take(g_vfs_lock, 100U);
    }
}

/**
 * @brief  Release the global VFS lock
 * @param  none
 * @retval void
 */
static void vfs_unlock(void)
{
    if (g_vfs_lock != NULL) {
        (void)lt_mutex_release(g_vfs_lock);
    }
}

/**
 * @brief  Check if a path string is a prefix of another path
 *
 * Handles edge cases like trailing slashes to ensure correct mount
 * point matching.
 *
 * @param  prefix : The prefix string to check against
 * @param  path   : The full path string
 * @retval 1 if prefix is a path prefix of path, 0 otherwise
 */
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

/**
 * @brief  Find the best (longest prefix match) mount point for a path
 *
 * Iterates through the mount table and returns the mount whose path
 * is the longest matching prefix of the given path.
 *
 * @param  path : The absolute path to resolve
 * @retval Pointer to the best matching mount point, NULL if none match
 */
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

/**
 * @brief  Get the relative path component after stripping the mount point prefix
 *
 * @param  mnt  : Pointer to the mount point
 * @param  path : The absolute path
 * @retval Pointer to the relative path within the filesystem
 */
static const char *vfs_get_relpath(struct vfs_mount_s *mnt, const char *path)
{
    size_t prefix_len = strlen(mnt->path);
    const char *rel = &path[prefix_len];

    if (*rel == '/') {
        rel = &rel[1U];
    }
    return rel;
}

/**
 * @brief  Allocate a free file descriptor slot
 *
 * Scans the global file descriptor table for an unused slot.
 * Resets the slot before returning.
 *
 * @param  none
 * @retval Pointer to the allocated file descriptor, NULL if table is full
 */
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

/**
 * @brief  Release a file descriptor slot back to the pool
 *
 * @param  file : Pointer to the file descriptor to free
 * @retval void
 */
static void vfs_free_file(struct vfs_file_s *file)
{
    if (file != NULL) {
        vfs_lock();
        (void)memset(file, 0, sizeof(struct vfs_file_s));
        vfs_unlock();
    }
}

/**
 * @brief  Get the file descriptor structure by fd number
 *
 * Validates the fd range and checks if the slot is in use.
 *
 * @param  fd : File descriptor number to look up
 * @retval Pointer to the file descriptor, NULL if invalid
 */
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

/* ========================  VFS Core Public Functions  ======================== */

/**
 * @brief  Initialize the VFS subsystem
 *
 * Creates the global mutex and clears all mount table and fd table entries.
 * Must be called before any other VFS API.
 *
 * @param  none
 * @retval void
 */
extern void vfs_init(void)
{
    g_vfs_lock = lt_mutex_create();
    (void)memset(g_vfs_mount_table, (int)0, sizeof(g_vfs_mount_table));
    (void)memset(g_vfs_fd_table, (int)0, sizeof(g_vfs_fd_table));
}

/**
 * @brief  Mount a filesystem at the specified path
 *
 * Registers the mount in the global mount table and calls the
 * filesystem's mount callback.
 *
 * @param  path : Mount point path (e.g., "/", "/sd")
 * @param  fs   : Pointer to the filesystem type descriptor
 * @param  data : Filesystem-specific mount data (optional)
 * @retval VFS_OK on success
 * @retval VFS_EINVAL if path or fs is NULL
 * @retval VFS_EBUSY if path is already mounted
 * @retval VFS_ENOSPC if mount table is full
 */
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

/**
 * @brief  Unmount a filesystem
 *
 * Finds the mount entry by path, calls the filesystem's unmount callback,
 * and clears the mount table slot.
 *
 * @param  path : Mount point path of the filesystem to unmount
 * @retval VFS_OK on success
 * @retval VFS_EINVAL if path is NULL
 * @retval VFS_ENOENT if no mount found at given path
 */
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

/**
 * @brief  Resolve a path to a VFS node
 *
 * Finds the best matching mount point and delegates to the
 * filesystem's lookup callback with the relative path.
 *
 * @param  path     : Absolute path to resolve
 * @param  out_node : Output buffer for the resolved node
 * @retval VFS_OK on success
 * @retval VFS_EINVAL if path or out_node is NULL
 * @retval VFS_ENOENT if no mount matches the path
 * @retval VFS_ENOTSUP if filesystem does not support lookup
 */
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

/**
 * @brief  Open a file or device by path
 *
 * Looks up the node, allocates a file descriptor, and calls the
 * node's open callback.
 *
 * @param  path  : Path of the file/device to open
 * @param  flags : Open flags (VFS_O_RDONLY, VFS_O_WRONLY, VFS_O_RDWR, etc.)
 * @retval File descriptor (>= 0) on success
 * @retval VFS_EINVAL if path is NULL
 * @retval VFS_ENOSPC if no free file descriptor slot
 * @retval VFS_ENOENT if path not found (from lookup)
 */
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

/**
 * @brief  Close an open file descriptor
 *
 * Calls the node's close callback (if any) and frees the fd slot.
 *
 * @param  fd : File descriptor to close
 * @retval VFS_OK on success
 * @retval VFS_EBADF if fd is invalid or not open
 */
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

/**
 * @brief  Read data from an open file
 *
 * @param  fd   : File descriptor
 * @param  buf  : Buffer to store the read data
 * @param  size : Number of bytes to read
 * @retval Number of bytes read on success (advances file position)
 * @retval VFS_EBADF if fd is invalid
 * @retval VFS_ENOTSUP if node does not support read
 */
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

/**
 * @brief  Write data to an open file
 *
 * @param  fd   : File descriptor
 * @param  buf  : Buffer containing data to write
 * @param  size : Number of bytes to write
 * @retval Number of bytes written on success (advances file position)
 * @retval VFS_EBADF if fd is invalid
 * @retval VFS_ENOTSUP if node does not support write
 */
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

/**
 * @brief  Perform I/O control operation on a file/device
 *
 * @param  fd   : File descriptor
 * @param  cmd  : I/O control command
 * @param  arg  : Command argument (device-specific)
 * @retval VFS_OK on success
 * @retval VFS_EBADF if fd is invalid
 * @retval VFS_ENOTSUP if node does not support ioctl
 */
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

/**
 * @brief  Reposition the read/write offset of an open file
 *
 * @param  fd     : File descriptor
 * @param  offset : Offset to apply
 * @param  whence : 0=SEEK_SET (from beginning), 1=SEEK_CUR (from current), 2=SEEK_END (from end)
 * @retval New file position on success
 * @retval VFS_EBADF if fd is invalid
 * @retval VFS_EINVAL if whence is invalid
 */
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

/**
 * @brief  Read a directory entry by index
 *
 * Looks up the directory node, then delegates to its readdir callback.
 *
 * @param  path   : Path of the directory
 * @param  index  : Index of the entry to read (0-based)
 * @param  dirent : Output buffer for the directory entry
 * @retval VFS_OK on success
 * @retval VFS_EINVAL if path or dirent is NULL
 * @retval VFS_ENOENT if path not found
 * @retval VFS_ENOTSUP if node does not support readdir
 */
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
