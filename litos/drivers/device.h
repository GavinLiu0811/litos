/**
 * @file          device.h
 * @author        Gavin Liu
 * @version       v0.1
 * @brief         Device management public interface for litos RTOS.
 *                Provides device registration, lookup, and standard
 *                I/O operations (open/close/read/write/ioctl).
 *                Designed to be easily portable across RTOS environments.
 *
 * Change Logs:
 * Date           Author       Notes
 * 2016-05-22     Gavin Liu    release
 */

#ifndef DEVICE_H_
#define DEVICE_H_

#include "litos_port.h"
#include "ipc.h"

#ifdef __cplusplus
extern "C" {
#endif
    
/** @brief Maximum number of devices that can be registered */
#ifndef LT_DEV_NUM_MAX
enum { LT_DEV_NUM_MAX = 64 };
#endif
    
/** @brief Device open mode flags (lower 3 bits) */
enum { 
    LT_DEVICE_FLAG_CLOSE  = (uint16_t)0x0000,         /**< device is closed */
    LT_DEVICE_FLAG_RDONLY = (uint16_t)0x0001,         /**< read only access */
    LT_DEVICE_FLAG_WRONLY = (uint16_t)0x0002,         /**< write only access */
    LT_DEVICE_FLAG_RDWR   = (uint16_t)0x0003,         /**< read and write */
    LT_DEVICE_FLAG_POLL   = (uint16_t)0x0004,         /**< block */
};
	
/** @brief Device attribute and mode flags */
enum {
    LT_DEVICE_FLAG_REMOVABLE  = (uint16_t)0x0008,  /**< removable device */
    LT_DEVICE_FLAG_STANDALONE = (uint16_t)0x0010,  /**< standalone device */
    LT_DEVICE_FLAG_ACTIVATED  = (uint16_t)0x0020,  /**< device is activated */
    LT_DEVICE_FLAG_SUSPENDED  = (uint16_t)0x0040,  /**< device is suspended */
    LT_DEVICE_FLAG_STREAM     = (uint16_t)0x0080,  /**< stream mode */
    LT_DEVICE_FLAG_INT_RX     = (uint16_t)0x0100,  /**< INT mode on Rx */
    LT_DEVICE_FLAG_DMA_RX     = (uint16_t)0x0200,  /**< DMA mode on Rx */
    LT_DEVICE_FLAG_INT_TX     = (uint16_t)0x0400,  /**< INT mode on Tx */
    LT_DEVICE_FLAG_DMA_TX     = (uint16_t)0x0800,  /**< DMA mode on Tx */
};
	
/** @brief Device control command codes */
enum {
    LT_DEVICE_CTRL_CONFIG      = (uint16_t)0x0001,   /**< configure device */
    LT_DEVICE_CTRL_SET_INT     = (uint16_t)0x0002,   /**< enable receive irq */
    LT_DEVICE_CTRL_CLR_INT     = (uint16_t)0x0004,   /**< disable receive irq */
    LT_DEVICE_CTRL_GET_INT     = (uint16_t)0x0008,   /**< get interrupt status */
    LT_DEVICE_CTRL_BLK_GETGEOME = (uint16_t)0x0010,  /**< get block device geometry */
    LT_DEVICE_CTRL_FIFOFLUSH   = (uint16_t)0x0020,   /**< flush FIFO */
};

/** @brief POSIX-compatible open flag aliases */
enum { O_RDONLY = LT_DEVICE_FLAG_RDONLY, O_WRONLY = LT_DEVICE_FLAG_WRONLY, O_RDWR = LT_DEVICE_FLAG_RDWR };	
	
/**
 * @brief Device class types
 */
enum lt_device_class_type
{
    LT_Device_Class_Char = 0,                           /**< character device */
    LT_Device_Class_Block,                              /**< block device */
    LT_Device_Class_NetIf,                              /**< net interface */
	LT_Device_Class_I2CDevice,                          /**< I2C device */
    LT_Device_Class_SPIDevice,                          /**< SPI device */
};
	

/**
 * @brief Generic device structure
 *
 * Core device descriptor used by all driver types.
 * Contains device identification, flags, reference counting,
 * and function pointers for standard I/O operations.
 */
struct lt_dev_s
{
    char name[LT_MAX_OBJ_NAME_LEN];                     /**< device name */
    enum lt_device_class_type type;                     /**< device type */

    uint16_t                   flag;                     /**< device flag */
    uint16_t                   open_flag;                /**< device open flag */

    uint8_t                	   ref_count;                /**< reference count */
    uint8_t                	   device_id;                /**< 0 - 255 */

    /** @name Common device interface operations */
    /** @{ */
    int32_t  (*init)   (struct lt_dev_s *dev);          /**< initialize the device */
    int32_t  (*open)   (struct lt_dev_s *dev, uint16_t oflag); /**< open the device */
    int32_t  (*close)  (struct lt_dev_s *dev);          /**< close the device */
    int32_t  (*read)   (struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos);  /**< read from device */
    int32_t  (*write)  (struct lt_dev_s *dev, const void *buffer, int32_t size, int32_t pos); /**< write to device */
    int32_t  (*ioctl)  (struct lt_dev_s *dev, uint32_t cmd, void *args); /**< device control */
    /** @} */

    void                     *priv_data;                /**<  private data */
};

/**
 * @brief Block device geometry structure
 */
// cppcheck-suppress misra-c2012-2.4
struct lt_dev_block_geometry_s
{
    uint32_t sector_count;                           /**< count of sectors */
    uint32_t bytes_per_sector;                       /**< number of bytes per sector */
    uint32_t block_size;                             /**< number of bytes to erase one block */
};

/**
 * @brief Sector arrange structure on block device
 */
// cppcheck-suppress misra-c2012-2.4
struct lt_dev_block_sectors_s
{
    uint32_t sector_begin;                           /**< begin sector */
    uint32_t sector_end;                             /**< end sector   */
};

/**
 * @brief Device information structure
 */
// cppcheck-suppress misra-c2012-2.4
struct lt_dev_info_s
{
    char name[LT_MAX_OBJ_NAME_LEN];                  /**< device name */
    enum lt_device_class_type type;                  /**< device type */
};

/**
 * @brief Register a device to the system
 *
 * @param dev   Pointer to the device structure to register
 * @param name  Device name string
 * @param flags Device flags (combination of LT_DEVICE_FLAG_*)
 *
 * @return 0 on success, -1 on failure (name conflict or table full)
 */
int32_t  lt_dev_register(struct lt_dev_s *dev, const char *name, uint16_t flags);

/**
 * @brief Unregister a device from the system
 *
 * @param dev Pointer to the device structure to unregister
 *
 * @return 0 on success, -1 if device not found
 */
int32_t  lt_dev_unregister(struct lt_dev_s *dev);

/**
 * @brief Initialize the device management subsystem
 *
 * Clears the device address table to empty state.
 */
void     lt_dev_init(void);

/**
 * @brief Find a device by name
 *
 * @param name Device name to search for
 *
 * @return Pointer to the lt_dev_s if found, NULL otherwise
 */
struct lt_dev_s* lt_dev_get_by_name(const char* name);

/**
 * @brief Open a device
 *
 * If the device has not been activated yet, this will call init first.
 * Then calls the device-specific open handler.
 *
 * @param dev   Pointer to the device
 * @param oflag Open flags (O_RDONLY, O_WRONLY, O_RDWR)
 *
 * @return 0 on success, negative error code on failure
 * @retval 0    Success
 * @retval -1   Device pointer is NULL
 * @retval -100 Init or open failed
 * @retval -200 Device is standalone and already opened
 */
int32_t  lt_dev_open(struct lt_dev_s *dev, uint16_t oflag);

/**
 * @brief Close a device
 *
 * Decrements reference count. Calls close handler when ref_count reaches 0.
 *
 * @param dev Pointer to the device
 *
 * @return 0 on success, -1 if device is NULL
 */
int32_t  lt_dev_close(struct lt_dev_s *dev);

/**
 * @brief Read data from a device
 *
 * @param dev    Pointer to the device
 * @param buffer Buffer to store read data
 * @param size   Number of bytes to read
 * @param pos    Read position offset
 *
 * @return Number of bytes read on success, -1 on failure
 */
int32_t  lt_dev_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos);

/**
 * @brief Write data to a device
 *
 * @param dev    Pointer to the device
 * @param buffer Buffer containing data to write
 * @param size   Number of bytes to write
 * @param pos    Write position offset
 *
 * @return Number of bytes written on success, -1 on failure
 */
int32_t  lt_dev_write(struct lt_dev_s *dev, const void *buffer, int32_t size, int32_t pos);

/**
 * @brief Perform control operation on a device
 *
 * @param dev  Pointer to the device
 * @param cmd  Control command code (LT_DEVICE_CTRL_*)
 * @param args Command-specific argument pointer
 *
 * @return 0 on success, -1 on failure
 */
int32_t  lt_dev_ioctl(struct lt_dev_s *dev, uint32_t cmd, void *args);

/**
 * @brief Get device info by index in the device list
 *
 * Used for enumerating all registered devices.
 *
 * @param dev   Output buffer to copy device info into
 * @param index Zero-based index into the device list
 *
 * @return 0 on success, -1 on invalid parameter, -2 if index out of range
 */
int32_t  lt_dev_get_list_info(struct lt_dev_s *dev, int32_t index);

#ifdef __cplusplus
}
#endif

#endif
