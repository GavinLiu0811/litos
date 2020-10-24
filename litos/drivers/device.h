/*
 * @file          device.c
 * @author        Gavin Liu
 * @version       v0.1
 * @brief         a implementation of device management,it is easy to port rtos environment.
 *                
 * Change Logs:
 * Date           Author       Notes
 * 2016-05-22     Gavin Liu    release
 */

#ifndef _DEVICE_H_
#define _DEVICE_H_


#include "litos_config.h"

#if LT_USING_DEVICE == 1
#ifdef __cplusplus
extern "C" {
#endif
#define DEVICE_FLAG_CLOSE            (uint16_t)0x0000          /**< device is closed */	
#define DEVICE_FLAG_RDONLY           (uint16_t)0x0001          /**< read only access */	
#define DEVICE_FLAG_WRONLY           (uint16_t)0x0002          /**< write only access */	
#define DEVICE_FLAG_RDWR             (uint16_t)0x0003          /**< read and write */
#define DEVICE_FLAG_BLOCK            (uint16_t)0x0004          /**< block */
	
#define DEVICE_FLAG_REMOVABLE        (uint16_t)0x0008          /**< removable device */	
#define DEVICE_FLAG_STANDALONE       (uint16_t)0x0010          /**< standalone device */	
#define DEVICE_FLAG_ACTIVATED        (uint16_t)0x0020          /**< device is activated */	
#define DEVICE_FLAG_SUSPENDED        (uint16_t)0x0040          /**< device is suspended */	
#define DEVICE_FLAG_STREAM           (uint16_t)0x0080          /**< stream mode */	
#define DEVICE_FLAG_INT_RX           (uint16_t)0x0100          /**< INT mode on Rx */	
#define DEVICE_FLAG_DMA_RX           (uint16_t)0x0200          /**< DMA mode on Rx */	
#define DEVICE_FLAG_INT_TX           (uint16_t)0x0400          /**< INT mode on Tx */	
#define DEVICE_FLAG_DMA_TX           (uint16_t)0x0800          /**< DMA mode on Tx */
	
#define DEVICE_CTRL_CONFIG           (uint16_t)0x0001    		/* configure device */	
#define DEVICE_CTRL_SET_INT          (uint16_t)0x0002    		/* enable receive irq */	
#define DEVICE_CTRL_CLR_INT          (uint16_t)0x0004    		/* disable receive irq */	
#define DEVICE_CTRL_GET_INT          (uint16_t)0x0008	
#define DEVICE_CTRL_BLK_GETGEOME   	 (uint16_t)0x0010


#define O_RDONLY    DEVICE_FLAG_RDONLY  
#define O_WRONLY    DEVICE_FLAG_WRONLY  
#define O_RDWR      DEVICE_FLAG_RDWR	

	
	
enum lt_device_class_type
{
    LT_Device_Class_Char = 0,                           /**< character device */
    LT_Device_Class_Block,                              /**< block device */
    LT_Device_Class_NetIf,                              /**< net interface */
	LT_Device_Class_I2CDevice,                          /**< I2C device */
    LT_Device_Class_SPIDevice,                          /**< SPI device */
};
	

	
struct lt_dev_s
{
    enum lt_device_class_type type;                     /**< device type */
    uint16_t                  flag;                     /**< device flag */
    uint16_t                  open_flag;                /**< device open flag */

    uint8_t                	  ref_count;                /**< reference count */
    uint8_t                	  device_id;                /**< 0 - 255 */


    /* common device interface */
    int  (*init)   (struct lt_dev_s *dev);
    int  (*open)   (struct lt_dev_s *dev, uint16_t oflag);
    int  (*close)  (struct lt_dev_s *dev);
    int  (*read)   (struct lt_dev_s *dev, void *buffer, int size,int pos);
    int  (*write)  (struct lt_dev_s *dev, const void *buffer, int size,int pos);
    int  (*ioctl)  (struct lt_dev_s *dev, uint8_t cmd, void *args);

    void                     *user_data;                /**< device private data */
};

struct lt_device_node
{
	char name[LT_MAX_OBJ_NAME_LEN];
	struct lt_dev_s *device;
	struct lt_device_node *next;
};

/**
 * block device geometry structure
 */
struct lt_dev_block_geometry_s
{
    uint32_t sector_count;                           /**< count of sectors */
    uint32_t bytes_per_sector;                       /**< number of bytes per sector */
    uint32_t block_size;                             /**< number of bytes to erase one block */
};

/**
 * sector arrange struct on block device
 */
struct lt_dev_block_sectors_s
{
    uint32_t sector_begin;                           /**< begin sector */
    uint32_t sector_end;                             /**< end sector   */
};


int  lt_dev_register(struct lt_dev_s *dev,const char *name,uint16_t flags);
int  lt_dev_unregister(struct lt_dev_s *dev);


void lt_device_init(void);
int  lt_dev_open(char *name,uint16_t oflag);
int  lt_dev_close(int fd);
int  lt_dev_read(int fd, void *buffer, int size,int pos);
int  lt_dev_write(int fd, const void *buffer, int size,int pos);
int  lt_dev_ioctl(int fd, uint8_t cmd, void *args);


#ifdef __cplusplus
}
#endif

#endif

#endif
