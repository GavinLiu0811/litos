#include "devfs.h"
#include "device.h"
#include <string.h>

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

// cppcheck-suppress misra-c2012-8.9
static const struct vfs_node_ops_s g_devfs_dir_ops = {
    .open    = NULL,
    .close   = NULL,
    .read    = NULL,
    .write   = NULL,
    .ioctl   = NULL,
    .readdir = devfs_node_readdir,
};

// cppcheck-suppress misra-c2012-8.9
static const struct vfs_node_ops_s g_devfs_dev_ops = {
    .open    = devfs_node_open,
    .close   = devfs_node_close,
    .read    = devfs_node_read,
    .write   = devfs_node_write,
    .ioctl   = devfs_node_ioctl,
    .readdir = NULL,
};

static const struct vfs_fs_ops_s g_devfs_ops = {
    .mount    = devfs_mount,
    .unmount  = devfs_unmount,
    .lookup   = devfs_lookup,
    .get_root = devfs_get_root,
};

const struct vfs_fs_s g_devfs = {
    .name = "devfs",
    .ops  = &g_devfs_ops,
};

static int32_t devfs_mount(struct vfs_mount_s *mnt, void *data)
{
    int32_t ret;

    (void)mnt;
    (void)data;

    (void)lt_dev_init();
    ret = VFS_OK;
    return ret;
}

static int32_t devfs_unmount(struct vfs_mount_s *mnt)
{
    (void)mnt;
    return VFS_OK;
}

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
