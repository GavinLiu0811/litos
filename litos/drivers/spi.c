/**
 * @file          spi.c
 * @author        Gavin Liu
 * @version       v0.1
 * @brief         SPI bus driver implementation for litos RTOS.
 *                Manages SPI adapter registration, device registration,
 *                and transfer operations. Supports multiple SPI buses,
 *                chip select management, and convenience functions for
 *                common SPI transaction patterns (write-then-read,
 *                write-only, read-only).
 *
 * Change Logs:
 * Date           Author       Notes
 * 2016-05-22     Gavin Liu    release
 */

#include "spi.h"

/** @brief Static list of registered SPI adapters, indexed by port number */
static struct lt_spi_adapter_s *spi_adapter_list[SPI_ADAPTER_NUM_MAX];

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief Initialize the SPI subsystem
 *
 * Clears the SPI adapter table to all NULL pointers.
 *
 * @return 0 on success
 */
int spi_init(void)
{
    int i;

    lt_enter_critical();
    for (i = 0; i < SPI_ADAPTER_NUM_MAX; i++) {
        // cppcheck-suppress misra-c2012-11.4
        spi_adapter_list[i] = (struct lt_spi_adapter_s *)0;
    }
    lt_exit_critical();

    return 0;
}

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief Register an SPI adapter on a specific port
 *
 * Creates a mutex for the adapter, calls the init callback,
 * and stores it in the adapter list.
 *
 * @param adpt Pointer to the SPI adapter structure
 * @param port Port number (0 to SPI_ADAPTER_NUM_MAX-1)
 *
 * @return 0 on success, -1 if port already occupied
 */
int spi_adapter_register(struct lt_spi_adapter_s *adpt, int port)
{
    int ret;

    lt_enter_critical();
    if (spi_adapter_list[port] == NULL) {
        adpt->lock = lt_mutex_create();
        ret = adpt->init(adpt);
        spi_adapter_list[port] = adpt;
    } else {
        ret = -1;
    }
    lt_exit_critical();

    return ret;
}

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief Register an SPI device
 *
 * Sets the device class to SPIDevice and registers with the device
 * management subsystem.
 *
 * @param spi_dev Pointer to the SPI device structure
 * @param name    Device name string
 * @param flags   Device flags
 *
 * @return Result of lt_dev_register (0 on success, -1 on failure)
 */
int spi_device_register(struct lt_spi_dev_s *spi_dev, char *name, uint16_t flags)
{
    int ret = 0;

    if (spi_dev == NULL) {
        ret = -1;
    } else {
        spi_dev->dev.type = LT_Device_Class_SPIDevice;
        ret = lt_dev_register(&(spi_dev->dev), name, flags);
    }
    return ret;
}

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief Attach chip select control functions to an SPI adapter
 *
 * Sets the CS init/take/release callbacks and calls init if provided.
 *
 * @param adpt    Pointer to the SPI adapter
 * @param init    Chip select GPIO init function
 * @param take    Chip select assert function
 * @param release Chip select deassert function
 */
void spi_adapter_attach_cs(struct lt_spi_adapter_s *adpt, cs_init_t init, cs_handle_t take, cs_handle_t release)
{
    adpt->cs_init = init;
    adpt->cs_take = take;
    adpt->cs_release = release;

    if (adpt->cs_init != NULL) {
        adpt->cs_init();
    }
}

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief Perform an SPI data transfer
 *
 * Takes the adapter lock, configures the adapter if the owner changed,
 * manages chip select (assert/deassert), and executes the transfer.
 *
 * @param dev Pointer to the SPI device
 * @param msg Pointer to the SPI message structure
 *
 * @return Number of bytes transferred on success, -1 on failure
 */
int spi_transfer(struct lt_dev_s *dev, struct lt_spi_msg_s *msg)
{
    int transferd = 0;
    int ret = 0;
    // cppcheck-suppress misra-c2012-11.3
    struct lt_spi_dev_s  *spi_dev = (struct lt_spi_dev_s *)dev;
    struct lt_spi_adapter_s *adpt = NULL;

    if (spi_dev == NULL) {
        ret = -1;
    } else if (dev->type != LT_Device_Class_SPIDevice) {
        ret = -1;
    } else if ((spi_dev->port < 0) || (spi_dev->port >= SPI_ADAPTER_NUM_MAX)) {
        ret = -1;
    } else {
        lt_enter_critical();
        adpt = spi_adapter_list[spi_dev->port];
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
                if (adpt->owner != spi_dev) {
                    adpt->owner = spi_dev;
                    adpt->configure(adpt, &(spi_dev->cfg));
                }

                if (msg->cs_take == 1u) {
                    if (adpt->cs_take != NULL) {
                        adpt->cs_take(spi_dev->cs_id);
                    }
                }
                transferd = adpt->transfer(adpt, msg);
                if (msg->cs_release == 1u) {
                    if (adpt->cs_release != NULL) {
                        adpt->cs_release(spi_dev->cs_id);
                    }
                }

                (void)lt_mutex_release(adpt->lock);
                ret = transferd;
            }
        }
    }
    return ret;
}

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief Configure an SPI device
 *
 * Applies the SPI device's configuration to its adapter.
 *
 * @param dev Pointer to the SPI device
 * @param cfg Pointer to the SPI configuration (unused, config from device is used)
 *
 * @return LT_OK on success, LT_ERR on failure
 */
lt_status spi_configure(struct lt_dev_s *dev, struct lt_spi_cfg_s *cfg)
{
    lt_status ret = LT_ERR;
    // cppcheck-suppress misra-c2012-11.3
    struct lt_spi_dev_s  *spi_dev = (struct lt_spi_dev_s *)dev;
    struct lt_spi_adapter_s *adpt = NULL;

    (void)cfg;

    if (spi_dev != NULL) {
        if ((spi_dev->port >= 0) && (spi_dev->port < SPI_ADAPTER_NUM_MAX)) {
            lt_enter_critical();
            adpt = spi_adapter_list[spi_dev->port];
            lt_exit_critical();

            if (adpt != NULL) {
                int lock_taken = (int)lt_mutex_take(adpt->lock, 10);
                if (lock_taken == (int)LT_OK) {
                    adpt->configure(adpt, &(spi_dev->cfg));
                    if (adpt->owner != spi_dev) {
                        adpt->owner = spi_dev;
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
 * @brief Write then read in one SPI transaction (CS held between)
 *
 * Sends txbuf (n_tx bytes), then receives into rxbuf (n_rx bytes).
 * Chip select is taken before the write and released after the read.
 *
 * @param dev   Pointer to the SPI device
 * @param txbuf Transmit buffer
 * @param n_tx  Number of bytes to transmit
 * @param rxbuf Receive buffer
 * @param n_rx  Number of bytes to receive
 *
 * @return Result of the second (read) transfer
 */
int spi_write_then_read(struct lt_dev_s *dev,
                        void *txbuf, unsigned n_tx,
                        void *rxbuf, unsigned n_rx)
{
    int ret;
    struct lt_spi_msg_s msg;

    (void)n_tx;
    (void)n_rx;

    msg.cs_take      = 1u;
    msg.cs_release   = 0u;
    // cppcheck-suppress misra-c2012-11.5
    msg.send_buffer  = (unsigned char *)txbuf;
    msg.recv_buffer  = NULL;
    msg.length       = n_tx;

    (void)spi_transfer(dev, &msg);

    msg.cs_take      = 0u;
    msg.cs_release   = 1u;
    msg.send_buffer  = NULL;
    // cppcheck-suppress misra-c2012-11.5
    msg.recv_buffer  = (unsigned char *)rxbuf;
    msg.length       = n_rx;

    ret = spi_transfer(dev, &msg);
    return ret;
}

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief Write two blocks in one SPI transaction (CS held between)
 *
 * Sends txbuf1 then txbuf2 in a single CS-asserted transaction.
 *
 * @param dev    Pointer to the SPI device
 * @param txbuf1 First transmit buffer
 * @param n_tx1  Number of bytes in first block
 * @param txbuf2 Second transmit buffer
 * @param n_tx2  Number of bytes in second block
 *
 * @return Result of the second transfer
 */
int spi_write_then_write(struct lt_dev_s *dev,
                         void *txbuf1, unsigned n_tx1,
                         void *txbuf2, unsigned n_tx2)
{
    int ret;
    struct lt_spi_msg_s msg;

    (void)n_tx2;

    msg.cs_take      = 1u;
    msg.cs_release   = 0u;
    // cppcheck-suppress misra-c2012-11.5
    msg.send_buffer  = (unsigned char *)txbuf1;
    msg.recv_buffer  = NULL;
    msg.length       = n_tx1;

    (void)spi_transfer(dev, &msg);

    msg.cs_take      = 0u;
    msg.cs_release   = 1u;
    // cppcheck-suppress misra-c2012-11.5
    msg.send_buffer  = (unsigned char *)txbuf2;
    msg.recv_buffer  = NULL;
    msg.length       = n_tx2;

    ret = spi_transfer(dev, &msg);
    return ret;
}

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief SPI write convenience function
 *
 * Sends data with chip select automatically managed.
 *
 * @param dev  Pointer to the SPI device
 * @param buf  Transmit buffer
 * @param n_tx Number of bytes to transmit
 *
 * @return Number of bytes transferred on success
 */
int spi_write(struct lt_dev_s *dev, void *buf, unsigned n_tx)
{
    struct lt_spi_msg_s msg;

    msg.cs_take      = 1u;
    msg.cs_release   = 1u;
    // cppcheck-suppress misra-c2012-11.5
    msg.send_buffer  = (unsigned char *)buf;
    msg.recv_buffer  = NULL;
    msg.length       = n_tx;

    return spi_transfer(dev, &msg);
}

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief SPI read convenience function
 *
 * Receives data with chip select automatically managed.
 *
 * @param dev  Pointer to the SPI device
 * @param buf  Receive buffer
 * @param n_rx Number of bytes to receive
 *
 * @return Number of bytes transferred on success
 */
int spi_read(struct lt_dev_s *dev, void *buf, unsigned n_rx)
{
    struct lt_spi_msg_s msg;

    msg.cs_take      = 1u;
    msg.cs_release   = 1u;
    msg.send_buffer  = NULL;
    // cppcheck-suppress misra-c2012-11.5
    msg.recv_buffer  = (unsigned char *)buf;
    msg.length       = n_rx;

    return spi_transfer(dev, &msg);
}
