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

static const struct vfs_node_ops_s g_devfs_dir_ops = {
    .open    = NULL,
    .close   = NULL,
    .read    = NULL,
    .write   = NULL,
    .ioctl   = NULL,
    .readdir = devfs_node_readdir,
};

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
    (void)mnt;
    (void)data;
    lt_dev_init();
    return VFS_OK;
}

static int32_t devfs_unmount(struct vfs_mount_s *mnt)
{
    (void)mnt;
    return VFS_OK;
}

static int32_t devfs_get_root(struct vfs_mount_s *mnt, struct vfs_node_s *out_node)
{
    memset(out_node, 0, sizeof(struct vfs_node_s));
    strcpy(out_node->name, "dev");
    out_node->type  = VFS_NODE_DIR;
    out_node->ops   = &g_devfs_dir_ops;
    out_node->mount = mnt;
    out_node->data  = NULL;
    return VFS_OK;
}

static int32_t devfs_lookup(struct vfs_mount_s *mnt, const char *relpath, struct vfs_node_s *out_node)
{
    int32_t dev_fd;
    struct lt_dev_s *dev;

    if (!mnt || !relpath || !out_node) {
        return VFS_EINVAL;
    }

    if (*relpath == '\0') {
        return devfs_get_root(mnt, out_node);
    }

    if (strchr(relpath, '/') != NULL) {
        return VFS_ENOENT;
    }


    dev = lt_dev_get_by_name(relpath);
    if (!dev) {
        return VFS_ENODEV;
    }

    memset(out_node, 0, sizeof(struct vfs_node_s));
    strncpy(out_node->name, relpath, VFS_NAME_MAX - 1);
    out_node->type  = VFS_NODE_DEV;
    out_node->ops   = &g_devfs_dev_ops;
    out_node->mount = mnt;
    out_node->data  = dev;
    return VFS_OK;
}

static int32_t devfs_node_open(struct vfs_node_s *node, struct vfs_file_s *file)
{
    struct lt_dev_s *dev;
    int32_t ret;

    if (!node || !file) {
        return VFS_EINVAL;
    }

    dev = (struct lt_dev_s *)node->data;
    if (!dev) {
        return VFS_ENODEV;
    }

    ret = lt_dev_open(dev, file->flags);
    if (ret != 0) {
        return ret;
    }

    file->private_data = dev;
    return VFS_OK;
}

static int32_t devfs_node_close(struct vfs_file_s *file)
{
    struct lt_dev_s *dev;

    if (!file) return VFS_EINVAL;

    dev = (struct lt_dev_s *)file->private_data;
    if (!dev) return VFS_ENODEV;

    return lt_dev_close(dev);
}

static int32_t devfs_node_read(struct vfs_file_s *file, void *buf, int32_t size)
{
    struct lt_dev_s *dev;

    if (!file) return VFS_EINVAL;

    dev = (struct lt_dev_s *)file->private_data;
    if (!dev) return VFS_ENODEV;

    if (!dev->read) {
        return VFS_ENOTSUP;
    }

    return dev->read(dev, buf, size, file->pos);
}

static int32_t devfs_node_write(struct vfs_file_s *file, const void *buf, int32_t size)
{
    struct lt_dev_s *dev;

    if (!file) return VFS_EINVAL;

    dev = (struct lt_dev_s *)file->private_data;
    if (!dev) return VFS_ENODEV;

    if (!dev->write) {
        return VFS_ENOTSUP;
    }

    return dev->write(dev, buf, size, file->pos);
}

static int32_t devfs_node_ioctl(struct vfs_file_s *file, uint32_t cmd, void *arg)
{
    struct lt_dev_s *dev;

    if (!file) return VFS_EINVAL;

    dev = (struct lt_dev_s *)file->private_data;
    if (!dev) return VFS_ENODEV;

    if (!dev->ioctl) {
        return VFS_ENOTSUP;
    }

    return dev->ioctl(dev, cmd, arg);
}

static int32_t devfs_node_readdir(struct vfs_node_s *dir, uint32_t index, struct vfs_dirent_s *dirent)
{
    struct lt_dev_s dev;
    int32_t result;

    (void)dir;

    if (!dirent) return VFS_EINVAL;

    result = lt_dev_get_list_info(&dev, index);
    if (result != 0) {
        return VFS_ENOENT;
    }

    memset(dirent, 0, sizeof(struct vfs_dirent_s));
    strncpy(dirent->name, dev.name, VFS_NAME_MAX - 1);
    dirent->type = VFS_NODE_DEV;
    return VFS_OK;
}