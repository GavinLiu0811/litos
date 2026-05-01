/**
 * @file          devfs.h
 * @author        Gavin Liu
 * @version       v0.1
 * @brief         Device File System (devfs) public interface.
 *                Maps litos device objects to a virtual file system,
 *                allowing devices to be accessed through standard
 *                VFS operations (open/read/write/ioctl).
 *
 * Change Logs:
 * Date           Author       Notes
 * 2016-05-22     Gavin Liu    release
 */

#ifndef DEVFS_H_
#define DEVFS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "vfs.h"

/** @brief Global devfs file system descriptor */
extern const struct vfs_fs_s g_devfs;

#ifdef __cplusplus
}
#endif

#endif /* _DEVFS_H_ */
