/**
  ******************************************************************************
  * @file    vfs.h                                                             *
  * @author  Gavin Liu                                                         *
  * @version V1.0.0                                                            *
  * @date    01-May-2026                                                       *
  * @brief   Virtual File System header file for litos RTOS                    *
  *                                                                             *
  * Defines the VFS layer types, structures, and API declarations.              *
  * Provides a unified file I/O interface over multiple filesystem types.       *
  *                                                                             *
  * ChangeLog:                                                                  *
  *            1. create file                      @ 01-May-2026 by Gavin Liu   *
  *                                                                             *
  ******************************************************************************/

#ifndef _VFS_H_
#define _VFS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>

/** @defgroup VFS_Config VFS Configuration Constants
 *  @{ */
#define VFS_PATH_MAX            128  /**< Maximum length of a path string */
#define VFS_NAME_MAX            32   /**< Maximum length of a filename/component name */
#define VFS_MAX_FD              32   /**< Maximum number of open file descriptors */
#define VFS_MAX_MOUNTS          8    /**< Maximum number of mount points */
/** @} */

/** @defgroup VFS_NodeType VFS Node Types
 *  @{ */
#define VFS_NODE_FILE           1    /**< Regular file node type */
#define VFS_NODE_DIR            2    /**< Directory node type */
#define VFS_NODE_DEV            3    /**< Device node type */
/** @} */

/** @defgroup VFS_OpenFlags VFS Open Flags
 *  @{ */
#ifndef VFS_O_RDONLY
#define VFS_O_RDONLY            0x0001 /**< Open for reading only */
#define VFS_O_WRONLY            0x0002 /**< Open for writing only */
#define VFS_O_RDWR              0x0003 /**< Open for reading and writing */
#define VFS_O_APPEND            0x0010 /**< Append mode: writes go to end of file */
#define VFS_O_TRUNC             0x0020 /**< Truncate file to zero length on open */
#define VFS_O_CREAT             0x0040 /**< Create file if it does not exist */
#endif
/** @} */

/** @defgroup VFS_ErrorCode VFS Error Codes
 *  @{ */
#define VFS_OK                  0     /**< Operation completed successfully */
#define VFS_EINVAL             -1     /**< Invalid argument */
#define VFS_ENOENT             -2     /**< No such file or directory */
#define VFS_ENOSPC             -3     /**< No space left / table full */
#define VFS_ENODEV             -4     /**< No such device */
#define VFS_EBUSY              -5     /**< Resource busy */
#define VFS_EIO                -6     /**< I/O error */
#define VFS_ENOTSUP            -7     /**< Operation not supported */
#define VFS_EBADF              -8     /**< Bad file descriptor */
#define VFS_ENOMEM             -9     /**< Out of memory */
/** @} */

/** @brief Forward declarations for VFS structures */
struct vfs_node_s;
struct vfs_file_s;
struct vfs_mount_s;
struct vfs_fs_s;
struct vfs_dirent_s;

/**
 * @brief VFS node operations table
 *
 * Each VFS node (file/directory/device) provides a set of operations
 * through this structure. NULL means the operation is not supported.
 */
struct vfs_node_ops_s {
    int32_t (*open)(struct vfs_node_s *node, struct vfs_file_s *file);   /**< Open the node */
    int32_t (*close)(struct vfs_file_s *file);                            /**< Close the node */
    int32_t (*read)(struct vfs_file_s *file, void *buf, int32_t size);    /**< Read data from node */
    int32_t (*write)(struct vfs_file_s *file, const void *buf, int32_t size); /**< Write data to node */
    int32_t (*ioctl)(struct vfs_file_s *file, uint32_t cmd, void *arg);    /**< Device I/O control */
    int32_t (*readdir)(struct vfs_node_s *dir, uint32_t index, struct vfs_dirent_s *dirent); /**< Read directory entry */
};

/**
 * @brief VFS filesystem operations table
 *
 * Each registered filesystem driver provides these operations.
 * NULL means the operation is not implemented.
 */
struct vfs_fs_ops_s {
    int32_t (*mount)(struct vfs_mount_s *mnt, void *data);        /**< Mount the filesystem */
    int32_t (*unmount)(struct vfs_mount_s *mnt);                  /**< Unmount the filesystem */
    int32_t (*lookup)(struct vfs_mount_s *mnt, const char *relpath, struct vfs_node_s *out_node); /**< Lookup a path relative to mount point */
    int32_t (*get_root)(struct vfs_mount_s *mnt, struct vfs_node_s *out_node); /**< Get the root node */
};

/**
 * @brief VFS filesystem descriptor
 *
 * Represents a registered filesystem type (e.g., FAT, littlefs).
 */
struct vfs_fs_s {
    const char *name;                /**< Filesystem type name */
    const struct vfs_fs_ops_s *ops;  /**< Pointer to filesystem operations */
};

/**
 * @brief VFS node structure
 *
 * Represents a file, directory, or device node in the VFS tree.
 */
struct vfs_node_s {
    char name[VFS_NAME_MAX];             /**< Node name (basename) */
    uint8_t type;                        /**< Node type (VFS_NODE_FILE/DIR/DEV) */
    const struct vfs_node_ops_s *ops;    /**< Node operation table */
    struct vfs_mount_s *mount;           /**< Pointer to the parent mount */
    void *data;                          /**< Device ptr / filesystem private inode ptr */
    uint32_t size;                       /**< Node size in bytes */
    uint32_t flags;                      /**< Node flags */
};

/**
 * @brief VFS file descriptor structure
 *
 * Represents an open file instance.
 */
struct vfs_file_s {
    uint8_t used;                       /**< Non-zero if this slot is in use */
    uint8_t fd;                         /**< File descriptor number */
    uint16_t flags;                     /**< Open flags (VFS_O_*) */
    uint32_t pos;                       /**< Current read/write position */
    struct vfs_node_s node;             /**< Copied node information */
    void *private_data;                 /**< Filesystem-specific private data */
};

/**
 * @brief VFS mount point structure
 *
 * Represents a mounted filesystem attached at a given path.
 */
struct vfs_mount_s {
    uint8_t used;                       /**< Non-zero if this slot is in use */
    char path[VFS_PATH_MAX];            /**< Mount point path */
    const struct vfs_fs_s *fs;          /**< Filesystem type descriptor */
    void *data;                         /**< Filesystem instance private data */
};

/**
 * @brief VFS directory entry structure
 */
struct vfs_dirent_s	 {
    char name[VFS_NAME_MAX];            /**< Entry name */
    uint8_t type;                       /**< Entry type (VFS_NODE_FILE/DIR/DEV) */
};

/**
 * @brief  Initialize the VFS subsystem
 *
 * Creates the global mutex and clears mount table and file descriptor table.
 * Must be called before any other VFS operations.
 *
 * @param  none
 * @retval void
 */
void    vfs_init(void);

/**
 * @brief  Mount a filesystem at the specified path
 *
 * @param  path : Mount point path (e.g., "/", "/sd")
 * @param  fs   : Pointer to the filesystem descriptor
 * @param  data : Filesystem-specific mount data (optional)
 * @retval VFS_OK on success, VFS_EBUSY if already mounted, VFS_ENOSPC if mount table is full
 */
int32_t vfs_mount(const char *path, const struct vfs_fs_s *fs, void *data);

/**
 * @brief  Unmount a filesystem
 *
 * @param  path : Mount point path of the filesystem to unmount
 * @retval VFS_OK on success, VFS_EINVAL for NULL input, VFS_ENOENT if not found
 */
int32_t vfs_unmount(const char *path);

/**
 * @brief  Open a file or device
 *
 * @param  path  : Path of the file/device to open
 * @param  flags : Open flags (VFS_O_RDONLY, VFS_O_WRONLY, VFS_O_RDWR, etc.)
 * @retval File descriptor on success (>= 0), negative error code on failure
 */
int32_t vfs_open(const char *path, uint16_t flags);

/**
 * @brief  Close a file descriptor
 *
 * @param  fd : File descriptor to close
 * @retval VFS_OK on success, VFS_EBADF if invalid fd
 */
int32_t vfs_close(int32_t fd);

/**
 * @brief  Read data from an open file
 *
 * @param  fd   : File descriptor
 * @param  buf  : Buffer to store read data
 * @param  size : Number of bytes to read
 * @retval Number of bytes read on success, negative error code on failure
 */
int32_t vfs_read(int32_t fd, void *buf, int32_t size);

/**
 * @brief  Write data to an open file
 *
 * @param  fd   : File descriptor
 * @param  buf  : Buffer containing data to write
 * @param  size : Number of bytes to write
 * @retval Number of bytes written on success, negative error code on failure
 */
int32_t vfs_write(int32_t fd, const void *buf, int32_t size);

/**
 * @brief  Perform I/O control operation on a file/device
 *
 * @param  fd   : File descriptor
 * @param  cmd  : I/O control command
 * @param  arg  : Command argument (device-specific)
 * @retval VFS_OK on success, negative error code on failure
 */
int32_t vfs_ioctl(int32_t fd, uint32_t cmd, void *arg);

/**
 * @brief  Reposition the read/write offset of an open file
 *
 * @param  fd     : File descriptor
 * @param  offset : Offset to set
 * @param  whence : 0=SEEK_SET (absolute), 1=SEEK_CUR (relative), 2=SEEK_END (from end)
 * @retval New file position on success, negative error code on failure
 */
int32_t vfs_lseek(int32_t fd, int32_t offset, int whence);

/**
 * @brief  Look up a node by path
 *
 * Resolves the given path through the mount table and filesystem.
 *
 * @param  path     : Absolute path to look up
 * @param  out_node : Output buffer for the resolved node
 * @retval VFS_OK on success, VFS_EINVAL for NULL input, VFS_ENOENT if not found
 */
int32_t vfs_lookup(const char *path, struct vfs_node_s *out_node);

/**
 * @brief  Read a directory entry by index
 *
 * @param  path   : Path of the directory
 * @param  index  : Index of the entry to read (0-based)
 * @param  dirent : Output buffer for the directory entry
 * @retval VFS_OK on success, negative error code on failure
 */
int32_t vfs_readdir(const char *path, uint32_t index, struct vfs_dirent_s *dirent);

#ifdef __cplusplus
}
#endif

#endif