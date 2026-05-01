/**
 * @file          devfs.c
 * @author        Gavin Liu
 * @version       v0.1
 * @brief         Device File System (devfs) implementation.
 *                Bridges the litos device model with the VFS layer so
 *                that registered devices appear as files under /dev/.
 *                Supports open/close/read/write/ioctl on device nodes
 *                and readdir on the /dev directory.
 *
 * Change Logs:
 * Date           Author       Notes
 * 2016-05-22     Gavin Liu    release
 */

#include "devfs.h"
#include "device.h"
#include <string.h>

/* Forward declarations for static functions */
static int32_t devfs_node_open(struct vfs_node_s *node, struct vfs_file_s *file);
static int32_t devfs_node_close(struct vfs_file_s *file);
static int32_t devfs_node_read(struct vfs_file_s *file, void *buf, int32_t size);
static int32_t devfs_node_write(struct vfs_file_s *file, const void *buf, int32_t size);
static int32_t devfs_node_ioctl(struct vfs_file_s *file, uint32_t cmd, void *arg);
static int32_t devfs_node_readdir(struct vfs_node_s *dir, uint32_t index, struct vfs_dirent_s *dirent);

static int32_t devfs_mount(struct vfs_mount_s *mnt, void *data);
static int32_t devfs_unmount(struct vfs_mount_s *mnt);
static int32_t devfs_lookup(struct vfs_mount_s *mnt, const char *relpath, struct vfs_node_s *out_node);
static int32_t devfs_get_root(struct vfs_mount_s *mnt, struct vfs_node_s *out_node);

/** @brief VFS node operations for the /dev directory node */
// cppcheck-suppress misra-c2012-8.9
static const struct vfs_node_ops_s g_devfs_dir_ops = {
    .open    = NULL,
    .close   = NULL,
    .read    = NULL,
    .write   = NULL,
    .ioctl   = NULL,
    .readdir = devfs_node_readdir,
};

/** @brief VFS node operations for individual device nodes */
// cppcheck-suppress misra-c2012-8.9
static const struct vfs_node_ops_s g_devfs_dev_ops = {
    .open    = devfs_node_open,
    .close   = devfs_node_close,
    .read    = devfs_node_read,
    .write   = devfs_node_write,
    .ioctl   = devfs_node_ioctl,
    .readdir = NULL,
};

/** @brief VFS filesystem operations for devfs */
static const struct vfs_fs_ops_s g_devfs_ops = {
    .mount    = devfs_mount,
    .unmount  = devfs_unmount,
    .lookup   = devfs_lookup,
    .get_root = devfs_get_root,
};

/** @brief Global devfs file system descriptor exposed to the VFS layer */
const struct vfs_fs_s g_devfs = {
    .name = "devfs",
    .ops  = &g_devfs_ops,
};

/**
 * @brief Mount the devfs filesystem
 *
 * Initializes the device subsystem and returns OK.
 *
 * @param mnt  VFS mount point information
 * @param data Mount data (unused)
 *
 * @return VFS_OK on success
 */
static int32_t devfs_mount(struct vfs_mount_s *mnt, void *data)
{
    int32_t ret;

    (void)mnt;
    (void)data;

    (void)lt_dev_init();
    ret = VFS_OK;
    return ret;
}

/**
 * @brief Unmount the devfs filesystem
 *
 * @param mnt VFS mount point information (unused)
 *
 * @return VFS_OK
 */
static int32_t devfs_unmount(struct vfs_mount_s *mnt)
{
    (void)mnt;
    return VFS_OK;
}

/**
 * @brief Get the root node of devfs (/dev)
 *
 * @param mnt      VFS mount point
 * @param out_node Output node structure to fill
 *
 * @return VFS_OK on success
 */
static int32_t devfs_get_root(struct vfs_mount_s *mnt, struct vfs_node_s *out_node)
{
    int32_t ret;

    (void)memset(out_node, 0, sizeof(struct vfs_node_s));
    (void)strcpy(out_node->name, "dev");
    out_node->type  = VFS_NODE_DIR;
    out_node->ops   = &g_devfs_dir_ops;
    out_node->mount = mnt;
    out_node->data  = NULL;
    ret = VFS_OK;
    return ret;
}

/**
 * @brief Look up a device node by path
 *
 * Given a relative path under the devfs mount point, finds the
 * corresponding registered device and creates a VFS node for it.
 *
 * @param mnt      VFS mount point
 * @param relpath  Relative path to look up (device name)
 * @param out_node Output node structure to fill
 *
 * @return VFS_OK on success, VFS_EINVAL/EINVAL for bad params,
 *         VFS_ENOENT if path contains '/', VFS_ENODEV if device not found
 */
static int32_t devfs_lookup(struct vfs_mount_s *mnt, const char *relpath, struct vfs_node_s *out_node)
{
    int32_t ret;
    struct lt_dev_s *dev;

    if (mnt == NULL) {
        ret = VFS_EINVAL;
    } else if (relpath == NULL) {
        ret = VFS_EINVAL;
    } else if (out_node == NULL) {
        ret = VFS_EINVAL;
    } else if (*relpath == '\0') {
        ret = devfs_get_root(mnt, out_node);
    } else if (strchr(relpath, '/') != NULL) {
        ret = VFS_ENOENT;
    } else {
        dev = lt_dev_get_by_name(relpath);
        if (dev == NULL) {
            ret = VFS_ENODEV;
        } else {
            (void)memset(out_node, 0, sizeof(struct vfs_node_s));
            (void)strncpy(out_node->name, relpath, VFS_NAME_MAX - 1);
            out_node->type  = VFS_NODE_DEV;
            out_node->ops   = &g_devfs_dev_ops;
            out_node->mount = mnt;
            out_node->data  = dev;
            ret = VFS_OK;
        }
    }
    return ret;
}

/**
 * @brief Open a device node
 *
 * Calls lt_dev_open on the underlying device and stores the device
 * pointer in the file's private data.
 *
 * @param node VFS node for the device
 * @param file VFS file to associate with the opened device
 *
 * @return VFS_OK on success, VFS_EINVAL/EINVAL for bad params,
 *         VFS_ENODEV if no device data
 */
static int32_t devfs_node_open(struct vfs_node_s *node, struct vfs_file_s *file)
{
    int32_t ret;
    struct lt_dev_s *dev;

    if (node == NULL) {
        ret = VFS_EINVAL;
    } else if (file == NULL) {
        ret = VFS_EINVAL;
    } else {
        // cppcheck-suppress misra-c2012-11.5
        dev = (struct lt_dev_s *)node->data;
        if (dev == NULL) {
            ret = VFS_ENODEV;
        } else {
            ret = lt_dev_open(dev, file->flags);
            if (ret == 0) {
                file->private_data = dev;
            }
        }
    }
    return ret;
}

/**
 * @brief Close a device node
 *
 * Calls lt_dev_close on the underlying device.
 *
 * @param file VFS file to close
 *
 * @return VFS_OK on success, VFS_EINVAL for bad params, VFS_ENODEV if no device data
 */
static int32_t devfs_node_close(struct vfs_file_s *file)
{
    int32_t ret;
    struct lt_dev_s *dev;

    if (file == NULL) {
        ret = VFS_EINVAL;
    } else {
        // cppcheck-suppress misra-c2012-11.5
        dev = (struct lt_dev_s *)file->private_data;
        if (dev == NULL) {
            ret = VFS_ENODEV;
        } else {
            ret = lt_dev_close(dev);
        }
    }
    return ret;
}

/**
 * @brief Read from a device node
 *
 * Delegates to the device's read callback.
 *
 * @param file VFS file being read
 * @param buf  Output buffer
 * @param size Number of bytes to read
 *
 * @return Number of bytes read on success, VFS_EINVAL or VFS_ENOTSUP on failure
 */
static int32_t devfs_node_read(struct vfs_file_s *file, void *buf, int32_t size)
{
    int32_t ret;
    struct lt_dev_s *dev;

    if (file == NULL) {
        ret = VFS_EINVAL;
    } else {
        // cppcheck-suppress misra-c2012-11.5
        dev = (struct lt_dev_s *)file->private_data;
        if (dev == NULL) {
            ret = VFS_ENODEV;
        } else if (dev->read == NULL) {
            ret = (int32_t)VFS_ENOTSUP;
        } else {
            ret = dev->read(dev, buf, size, file->pos);
        }
    }
    return ret;
}

/**
 * @brief Write to a device node
 *
 * Delegates to the device's write callback.
 *
 * @param file VFS file being written
 * @param buf  Data buffer to write
 * @param size Number of bytes to write
 *
 * @return Number of bytes written on success, VFS_EINVAL or VFS_ENOTSUP on failure
 */
static int32_t devfs_node_write(struct vfs_file_s *file, const void *buf, int32_t size)
{
    int32_t ret;
    struct lt_dev_s *dev;

    if (file == NULL) {
        ret = VFS_EINVAL;
    } else {
        // cppcheck-suppress misra-c2012-11.5
        dev = (struct lt_dev_s *)file->private_data;
        if (dev == NULL) {
            ret = VFS_ENODEV;
        } else if (dev->write == NULL) {
            ret = (int32_t)VFS_ENOTSUP;
        } else {
            ret = dev->write(dev, buf, size, file->pos);
        }
    }
    return ret;
}

/**
 * @brief IOCTL on a device node
 *
 * Delegates to the device's ioctl callback.
 *
 * @param file VFS file for the device
 * @param cmd  IOCTL command
 * @param arg  Command argument
 *
 * @return 0 on success, VFS_EINVAL or VFS_ENOTSUP on failure
 */
static int32_t devfs_node_ioctl(struct vfs_file_s *file, uint32_t cmd, void *arg)
{
    int32_t ret;
    struct lt_dev_s *dev;

    if (file == NULL) {
        ret = VFS_EINVAL;
    } else {
        // cppcheck-suppress misra-c2012-11.5
        dev = (struct lt_dev_s *)file->private_data;
        if (dev == NULL) {
            ret = VFS_ENODEV;
        } else if (dev->ioctl == NULL) {
            ret = (int32_t)VFS_ENOTSUP;
        } else {
            ret = dev->ioctl(dev, cmd, arg);
        }
    }
    return ret;
}

/**
 * @brief Read directory entries from the /dev directory
 *
 * Iterates the registered device list by index and fills a dirent
 * structure for each device found.
 *
 * @param dir    VFS directory node (unused)
 * @param index  Entry index (0-based)
 * @param dirent Output dirent structure to fill
 *
 * @return VFS_OK on success, VFS_EINVAL for bad params, VFS_ENOENT if no more entries
 */
static int32_t devfs_node_readdir(struct vfs_node_s *dir, uint32_t index, struct vfs_dirent_s *dirent)
{
    int32_t ret;
    struct lt_dev_s dev;
    int32_t result;

    (void)dir;

    if (dirent == NULL) {
        ret = VFS_EINVAL;
    } else {
        result = lt_dev_get_list_info(&dev, (int32_t)index);
        if (result != 0) {
            ret = (int32_t)VFS_ENOENT;
        } else {
            (void)memset(dirent, 0, sizeof(struct vfs_dirent_s));
            (void)strncpy(dirent->name, dev.name, VFS_NAME_MAX - 1);
            dirent->type = VFS_NODE_DEV;
            ret = VFS_OK;
        }
    }
    return ret;
}
