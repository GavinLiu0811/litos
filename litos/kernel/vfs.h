#ifndef _VFS_H_
#define _VFS_H_

#include "litos.h"

#define VFS_NAME_LENGTH_MAX    32

enum file_type_e{
	FILE_TYPT_DIR = 0,
	FILE_TYPT_FILE,
	FILE_TYPT_DEVICE,
};

struct file_node_s;

struct file_ops_s{
    int32_t  (*init)   (struct file_node_s *dev);
    int32_t  (*open)   (struct file_node_s *dev, uint16_t oflag);
    int32_t  (*close)  (struct file_node_s *dev);
    int32_t  (*read)   (struct file_node_s *dev, void *buffer, int size,int pos);
    int32_t  (*write)  (struct file_node_s *dev, const void *buffer, int size,int pos);
    int32_t  (*ioctl)  (struct file_node_s *dev, uint8_t cmd, void *args);
};

struct file_node_s {
	char                  name[VFS_NAME_LENGTH_MAX + 1];
	enum file_type_e      type;
	mutex_t               lock;
	struct file_ops_s    *ops;
	void                 *priv_data;
	struct file_node_s   *next;
	struct file_node_s   *upper;
	struct file_node_s   *lower;
};

void vfs_init(void);
int  vfs_register(struct file_node_s *file,const char *name,uint16_t flags);
int  vfs_unregister(struct file_node_s *file);


int open(char *name,uint16_t oflag);
int close(int fd);
int read(int fd, void *buffer, int size,int pos);
int write(int fd, const void *buffer, int size,int pos);
int ioctl(int fd, uint8_t cmd, void *args);


#endif
