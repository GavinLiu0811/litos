/**
 * @file          i2c.h
 * @author        Gavin Liu
 * @version       v0.1
 * @brief         I2C bus driver interface for litos RTOS.
 *                Provides I2C adapter management, device registration,
 *                and transfer operations including master send/receive,
 *                combined read/write with repeated start, and bus scanning.
 *
 * Change Logs:
 * Date           Author       Notes
 * 2016-05-22     Gavin Liu    release
 */

#ifndef I2C_H_
#define I2C_H_


#include "device.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Maximum number of I2C adapter instances and max message length */
enum { I2C_ADAPTER_NUM_MAX = 5, LT_I2C_MSG_LEN_MAX = 256 };

/** @brief I2C message flags */
enum { LT_I2C_WR = 0x0000, LT_I2C_RD = (1u << 0), LT_I2C_ADDR_10BIT = (1u << 2), LT_I2C_NO_START = (1u << 4), LT_I2C_IGNORE_NACK = (1u << 5), LT_I2C_NO_READ_ACK = (1u << 6), LT_I2C_REPEATED_START = (1u << 7) };

/**
 * @brief I2C bus configuration structure
 */
struct lt_i2c_cfg_s{
	int speed;      /**< I2C clock speed in Hz */
	int width;      /**< data width in bits */
  uint16_t flags;  /**< I2C configuration flags */
};

/**
 * @brief I2C message structure
 *
 * Describes a single I2C transfer segment.
 */
struct lt_i2c_msg_s{
    uint16_t addr;       /**< slave device address (7 or 10 bit) */
    unsigned char *buff; /**< data buffer */
    int flags;           /**< message flags (LT_I2C_RD, LT_I2C_WR, etc.) */
    int length;          /**< number of bytes to transfer */
};

/**
 * @brief I2C slave device structure
 *
 * Represents a specific I2C device connected to an I2C bus.
 */
struct lt_i2c_dev_s{
    struct lt_dev_s dev;     /**< base device structure */
    int  port;               /**< I2C adapter port number */
    unsigned short address;  /**< I2C slave address (7-bit) */
    struct lt_i2c_cfg_s cfg; /**< I2C configuration for this device */
    void *user_data;         /**< user-specific private data */
};

/**
 * @brief I2C adapter (bus controller) structure
 *
 * Represents an I2C master bus controller.
 */
struct lt_i2c_adapter_s{
    int  (*init)(struct lt_i2c_adapter_s *adpt);                         /**< initialize the I2C adapter */
    int  (*configure)(struct lt_i2c_adapter_s *adpt, struct lt_i2c_cfg_s *cfg); /**< apply configuration */
    int  (*transfer)(struct lt_i2c_adapter_s *adpt, struct lt_i2c_msg_s *msg, int num); /**< execute multi-message transfer */
    struct lt_i2c_dev_s *owner; /**< currently configured I2C device */
    void *user_data;            /**< user-specific private data */
    mutex_t lock;               /**< mutex for bus access synchronization */
};

/*  for i2c adapter drivers */
/**
 * @brief Initialize the I2C subsystem
 */
void i2c_init(void);

/**
 * @brief Register an I2C adapter (bus controller)
 *
 * @param adpt Pointer to the I2C adapter structure
 * @param port Port number to assign
 *
 * @return 0 on success, -1 if port already in use
 */
int  i2c_adapter_register(struct lt_i2c_adapter_s *adpt, int port);

/*  for i2c slave address drivers */
/**
 * @brief Register an I2C slave device
 *
 * @param i2c_dev Pointer to the I2C device structure
 * @param name    Device name string
 * @param flags   Device flags
 *
 * @return 0 on success, -1 on failure
 */
int  i2c_device_register(struct lt_i2c_dev_s *i2c_dev, char *name, uint16_t flags);

/**
 * @brief Perform an I2C multi-message transfer
 *
 * @param dev Pointer to the I2C device
 * @param msg Array of I2C messages
 * @param num Number of messages in the array
 *
 * @return Number of bytes transferred on success, -1 on failure
 */
int  i2c_transfer(struct lt_dev_s *dev, struct lt_i2c_msg_s *msg, int num);

/**
 * @brief Configure an I2C device
 *
 * @param dev Pointer to the I2C device
 * @param cfg Pointer to the I2C configuration
 *
 * @return LT_OK on success, LT_ERR on failure
 */
lt_status i2c_configure(struct lt_dev_s *dev, struct lt_i2c_cfg_s *cfg);

/**
 * @brief I2C master send (write to slave)
 *
 * @param dev    Pointer to the I2C device
 * @param buffer Data buffer to send
 * @param size   Number of bytes to send
 *
 * @return Number of bytes sent on success
 */
int lt_i2c_master_send(struct lt_dev_s *dev, uint8_t *buffer, int size);

/**
 * @brief I2C master receive (read from slave)
 *
 * @param dev    Pointer to the I2C device
 * @param buffer Buffer to store received data
 * @param size   Number of bytes to receive
 *
 * @return Number of bytes received on success
 */
int lt_i2c_master_recv(struct lt_dev_s *dev, uint8_t *buffer, int size);

/**
 * @brief Read from a device register address (combined write + repeated start + read)
 *
 * @param dev    Pointer to the I2C device
 * @param addr   Register address to read from
 * @param buffer Buffer to store received data
 * @param size   Number of bytes to read
 *
 * @return Number of bytes read on success
 */
int lt_i2c_read_from_addr(struct lt_dev_s *dev, uint8_t addr, uint8_t *buffer, int size);

/**
 * @brief Write to a device register address (register address prepended to data)
 *
 * @param dev    Pointer to the I2C device
 * @param addr   Register address to write to
 * @param buffer Data buffer to send
 * @param size   Number of bytes to write
 *
 * @return Number of bytes written on success
 */
int lt_i2c_write_to_addr(struct lt_dev_s *dev, uint8_t addr, uint8_t *buffer, int size);

/**
 * @brief Scan I2C bus for connected devices
 *
 * Probes all possible 7-bit addresses (1-126) and records responsive ones.
 *
 * @param dev           Pointer to the I2C device (for bus reference)
 * @param found_devices Output buffer to store found addresses (can be NULL)
 * @param max_devices   Maximum number of devices to record
 *
 * @return Number of devices found on the bus
 */
int i2c_bus_scan(struct lt_dev_s *dev, uint8_t *found_devices, int max_devices);

#ifdef __cplusplus
}
#endif

#endif
