/**
 * @file          i2c.c
 * @author        Gavin Liu
 * @version       v0.1
 * @brief         I2C bus driver implementation for litos RTOS.
 *                Manages I2C adapter registration, device registration,
 *                and transfer operations. Supports multi-message transfers,
 *                master send/receive, combined register read/write with
 *                repeated start, and bus scanning.
 *
 * Change Logs:
 * Date           Author       Notes
 * 2016-05-22     Gavin Liu    release
 */

#include "i2c.h"

/** @brief Static list of registered I2C adapters, indexed by port number */
static struct lt_i2c_adapter_s *i2c_adapter_list[I2C_ADAPTER_NUM_MAX];

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief Initialize the I2C subsystem
 *
 * Clears the I2C adapter table to all NULL pointers.
 */
void i2c_init(void)
{
    int i;
    lt_enter_critical();
    for (i = 0; i < I2C_ADAPTER_NUM_MAX; i++) {
        // cppcheck-suppress misra-c2012-11.4
        i2c_adapter_list[i] = (struct lt_i2c_adapter_s *)0;
    }
    lt_exit_critical();
}

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief Register an I2C adapter on a specific port
 *
 * Creates a mutex for the adapter, calls the init callback,
 * and stores it in the adapter list.
 *
 * @param adpt Pointer to the I2C adapter structure
 * @param port Port number (0 to I2C_ADAPTER_NUM_MAX-1)
 *
 * @return 0 on success, -1 if port already occupied
 */
int i2c_adapter_register(struct lt_i2c_adapter_s *adpt, int port)
{
    int ret = -1;
    lt_enter_critical();
    if (i2c_adapter_list[port] == NULL) {
        adpt->lock = lt_mutex_create();
        ret = adpt->init(adpt);
        i2c_adapter_list[port] = adpt;
    } else {
        ret = -1;
    }
    lt_exit_critical();
    return ret;
}

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief Register an I2C device
 *
 * Sets the device class to I2CDevice and registers with the device
 * management subsystem.
 *
 * @param i2c_dev Pointer to the I2C device structure
 * @param name    Device name string
 * @param flags   Device flags
 *
 * @return 0 on success, -1 on failure (i2c_dev is NULL or registration fails)
 */
int i2c_device_register(struct lt_i2c_dev_s *i2c_dev, char *name, uint16_t flags)
{
    int ret = -1;

    if (i2c_dev != NULL) {
        i2c_dev->dev.type = LT_Device_Class_I2CDevice;
        ret = lt_dev_register(&(i2c_dev->dev), name, flags);
    }
    return ret;
}

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief Perform an I2C multi-message transfer
 *
 * Takes the adapter lock, configures the adapter if the owner changed,
 * fills message addresses from the device, and executes the transfer.
 *
 * @param dev Pointer to the I2C device
 * @param msg Array of I2C messages to transfer
 * @param num Number of messages in the array
 *
 * @return Number of bytes transferred on success, -1 on failure
 */
int i2c_transfer(struct lt_dev_s *dev, struct lt_i2c_msg_s *msg, int num)
{
    int i;
    int transferd = 0;
    int ret = -1;
    // cppcheck-suppress misra-c2012-11.3
    struct lt_i2c_dev_s  *i2c_dev = (struct lt_i2c_dev_s *)dev;
    struct lt_i2c_adapter_s *adpt = NULL;

    if (i2c_dev == NULL) {
        ret = -1;
    } else if (dev->type != LT_Device_Class_I2CDevice) {
        ret = -1;
    } else if ((i2c_dev->port < 0) || (i2c_dev->port >= I2C_ADAPTER_NUM_MAX)) {
        ret = -1;
    } else {
        lt_enter_critical();
        adpt = i2c_adapter_list[i2c_dev->port];
        lt_exit_critical();

        if (adpt == NULL) {
            ret = -1;
        } else if (adpt->lock == NULL) {
            ret = -1;
        } else {
            int lock_taken = (int)lt_mutex_take(adpt->lock, 10);
            if (lock_taken != (int)LT_OK) {
                ret = -1;
            } else {
                if (adpt->owner != i2c_dev) {
                    adpt->owner = i2c_dev;
                    if (adpt->configure != NULL) {
                        adpt->configure(adpt, &(i2c_dev->cfg));
                    }
                }

                for (i = 0; i < num; i++) {
                    msg[i].addr = i2c_dev->address;
                }

                transferd = adpt->transfer(adpt, msg, num);

                (void)lt_mutex_release(adpt->lock);
                ret = transferd;
            }
        }
    }
    return ret;
}

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief Configure an I2C device
 *
 * Applies the I2C device's configuration to its adapter.
 *
 * @param dev Pointer to the I2C device
 * @param cfg Pointer to the I2C configuration (unused, config from device is used)
 *
 * @return LT_OK on success, LT_ERR on failure
 */
lt_status i2c_configure(struct lt_dev_s *dev, struct lt_i2c_cfg_s *cfg)
{
    lt_status ret = LT_ERR;
    // cppcheck-suppress misra-c2012-11.3
    struct lt_i2c_dev_s  *i2c_dev = (struct lt_i2c_dev_s *)dev;
    struct lt_i2c_adapter_s *adpt = NULL;

    (void)cfg;

    if (i2c_dev != NULL) {
        if ((i2c_dev->port >= 0) && (i2c_dev->port < I2C_ADAPTER_NUM_MAX)) {
            lt_enter_critical();
            adpt = i2c_adapter_list[i2c_dev->port];
            lt_exit_critical();

            if (adpt != NULL) {
                int lock_taken = (int)lt_mutex_take(adpt->lock, 10);
                if (lock_taken == (int)LT_OK) {
                    adpt->configure(adpt, &(i2c_dev->cfg));
                    if (adpt->owner != i2c_dev) {
                        adpt->owner = i2c_dev;
                    }
                    (void)lt_mutex_release(adpt->lock);
                    ret = LT_OK;
                }
            }
        }
    }
    return ret;
}


// cppcheck-suppress misra-c2012-8.7
/**
 * @brief I2C master send - write data to a slave device
 *
 * Sends a buffer of data to the I2C slave.
 *
 * @param dev    Pointer to the I2C device
 * @param buffer Data buffer to send
 * @param size   Number of bytes to send
 *
 * @return Number of bytes sent on success
 */
int lt_i2c_master_send(struct lt_dev_s *dev, uint8_t *buffer, int size)
{
    struct lt_i2c_msg_s msg;
    int result;

    msg.buff   = buffer;
    msg.length = size;
    msg.flags  = LT_I2C_WR;

    result = i2c_transfer(dev, &msg, 1);
    if (result > 0) {
        result = size;
    }
    return result;
}

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief I2C master receive - read data from a slave device
 *
 * Reads a buffer of data from the I2C slave.
 *
 * @param dev    Pointer to the I2C device
 * @param buffer Buffer to store received data
 * @param size   Number of bytes to receive
 *
 * @return Number of bytes received on success
 */
int lt_i2c_master_recv(struct lt_dev_s *dev, uint8_t *buffer, int size)
{
    struct lt_i2c_msg_s msg;
    int result;

    msg.buff   = buffer;
    msg.length = size;
    msg.flags  = LT_I2C_RD;

    result = i2c_transfer(dev, &msg, 1);
    if (result > 0) {
        result = size;
    }
    return result;
}

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief Read from a device register using combined write + repeated start + read
 *
 * Writes the register address, then issues a repeated start condition
 * and reads data from that register.
 *
 * @param dev    Pointer to the I2C device
 * @param addr   Register address to read from
 * @param buffer Buffer to store received data
 * @param size   Number of bytes to read
 *
 * @return Number of bytes read on success
 */
int lt_i2c_read_from_addr(struct lt_dev_s *dev, uint8_t addr, uint8_t *buffer, int size)
{
    struct lt_i2c_msg_s msg[2];
    int result;
    uint8_t reg = addr;

    msg[0].buff   = &reg;
    msg[0].length = 1;
    msg[0].flags  = LT_I2C_WR;

    msg[1].buff   = buffer;
    msg[1].length = size;
    msg[1].flags  = LT_I2C_RD | LT_I2C_REPEATED_START;

    result = i2c_transfer(dev, msg, 2);
    if (result > 0) {
        result = size;
    }
    return result;
}

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief Write to a device register (register address prepended to data)
 *
 * Prepends the register address byte to the data buffer and sends it
 * in a single I2C write message. Handles data splitting if the message
 * exceeds the maximum I2C message length.
 *
 * @param dev    Pointer to the I2C device
 * @param addr   Register address to write to
 * @param buffer Data buffer to write
 * @param size   Number of bytes to write (capped at LT_I2C_MSG_LEN_MAX)
 *
 * @return Number of bytes written (excluding the address byte) on success
 */
int lt_i2c_write_to_addr(struct lt_dev_s *dev, uint8_t addr, uint8_t *buffer, int size)
{
    struct lt_i2c_msg_s msg;
    int ret;
    int write_len = 0;
    uint8_t write_buffer[LT_I2C_MSG_LEN_MAX + 1];
    int i;

    write_len = (size > LT_I2C_MSG_LEN_MAX) ? LT_I2C_MSG_LEN_MAX : size;

    write_buffer[0] = addr;
    for (i = 0; i < write_len; i++) {
        write_buffer[i + 1] = buffer[i];
    }

    msg.buff   = write_buffer;
    msg.length = write_len + 1;
    msg.flags  = LT_I2C_WR;

    ret = i2c_transfer(dev, &msg, 1);
    if (ret > 0) {
        ret = write_len;
    }
    return ret;
}

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief Scan the I2C bus for connected devices
 *
 * Probes all possible 7-bit addresses (1-126) by attempting a write
 * of 0 bytes. Responsive addresses are recorded in the output buffer.
 * Temporarily overrides the device address during probing.
 *
 * @param dev           Pointer to the I2C device (used for bus reference)
 * @param found_devices Output buffer to store found I2C addresses (can be NULL)
 * @param max_devices   Maximum number of addresses to record in the buffer
 *
 * @return Number of devices found on the bus
 */
int i2c_bus_scan(struct lt_dev_s *dev, uint8_t *found_devices, int max_devices)
{
    int count = 0;
    uint8_t dummy_data = 0;
    uint8_t addr;

    for (addr = 1u; addr < 127u; addr++) {
        struct lt_i2c_msg_s msg;
        // cppcheck-suppress misra-c2012-11.3
        struct lt_i2c_dev_s *i2c_dev = (struct lt_i2c_dev_s *)dev;
        uint16_t original_addr;
        int result;

        msg.addr = (uint16_t)addr;
        msg.flags = LT_I2C_WR;
        msg.buff = &dummy_data;
        msg.length = 0;

        original_addr = i2c_dev->address;
        i2c_dev->address = (uint16_t)addr;

        result = i2c_transfer(dev, &msg, 1);

        i2c_dev->address = original_addr;

        if (result >= 0) {
            if ((found_devices != NULL) && (count < max_devices)) {
                found_devices[count] = addr;
            }
            count++;
        }
    }

    return count;
}
