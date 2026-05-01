/**
 * @file          spi.h
 * @author        Gavin Liu
 * @version       v0.1
 * @brief         SPI bus driver interface for litos RTOS.
 *                Provides SPI adapter management, device registration,
 *                and transfer operations including standard SPI modes
 *                (0-3), configurable clock phase/polarity, bit order,
 *                and chip select handling.
 *
 * Change Logs:
 * Date           Author       Notes
 * 2016-05-22     Gavin Liu    release
 */

#ifndef SPI_H_
#define SPI_H_

#include "device.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Maximum number of SPI adapter instances */
enum { SPI_ADAPTER_NUM_MAX = 5 };

/** @brief SPI mode flags: clock phase and polarity */
enum { LT_SPI_CPHA = (1<<0), LT_SPI_CPOL = (1<<1) };            /* clock phase, clock polarity */

/**
 * @brief SPI mode timing description
 *
 * At CPOL=0 the base value of the clock is zero
 *  - For CPHA=0, data are captured on the clock's rising edge (low->high transition)
 *    and data are propagated on a falling edge (high->low clock transition).
 *  - For CPHA=1, data are captured on the clock's falling edge and data are
 *    propagated on a rising edge.
 * At CPOL=1 the base value of the clock is one (inversion of CPOL=0)
 *  - For CPHA=0, data are captured on clock's falling edge and data are propagated
 *    on a rising edge.
 *  - For CPHA=1, data are captured on clock's rising edge and data are propagated
 *    on a falling edge.
 */

/** @brief SPI bit order flag */
enum { LT_SPI_LSB = (0<<2), LT_SPI_MSB = (1<<2) };

/** @brief SPI master/slave mode flag */
enum { LT_SPI_MASTER = (0<<3), LT_SPI_SLAVE = (1<<3) };

/** @brief Predefined SPI mode identifiers (0-3) */
enum { LT_SPI_MODE_0 = (0 | 0), LT_SPI_MODE_1 = (0 | LT_SPI_CPHA), LT_SPI_MODE_2 = (LT_SPI_CPOL | 0), LT_SPI_MODE_3 = (LT_SPI_CPOL | LT_SPI_CPHA) };

/** @brief Mask for mode-related bits (CPHA, CPOL, MSB) */
enum { LT_SPI_MODE_MASK = (LT_SPI_CPHA | LT_SPI_CPOL | LT_SPI_MSB) };

/** @brief Additional SPI control flags */
enum { LT_SPI_CS_HIGH = (1<<4), LT_SPI_NO_CS = (1<<5), LT_SPI_3WIRE = (1<<6), LT_SPI_READY = (1<<7) };

/** @brief Chip select init function type */
typedef void (*cs_init_t)(void) ;
/** @brief Chip select handle function type (takes CS ID as parameter) */
typedef void (*cs_handle_t)(int) ;

/**
 * @brief SPI configuration structure
 */
struct lt_spi_cfg_s{
	int speed;   /**< SPI clock speed in Hz */
	int mode;    /**< SPI mode flags (LT_SPI_MODE_*, LT_SPI_MSB/LSB) */
	int width;   /**< data width in bits */
};

/**
 * @brief SPI message structure
 *
 * Note: For data width > 8 bits, length represents the number of words, not bytes.
 * For 16-bit mode, length should be the number of 16-bit words to transfer.
 */
struct lt_spi_msg_s{
	unsigned char *send_buffer; /**< transmit data buffer (NULL if receive-only) */
	unsigned char *recv_buffer; /**< receive data buffer (NULL if transmit-only) */
	unsigned int   length;      /**< number of bytes/words to transfer */
	unsigned       cs_take:1;   /**< take chip select before transfer */
	unsigned       cs_release:1;/**< release chip select after transfer */
};

/**
 * @brief SPI slave device structure
 *
 * Represents a specific SPI device connected to an SPI bus.
 */
struct lt_spi_dev_s{
	struct lt_dev_s dev;    /**< base device structure */
	int  port;              /**< SPI adapter port number */
    int  cs_id;             /**< chip select line ID */
	struct lt_spi_cfg_s cfg; /**< SPI configuration for this device */
	void *user_data;        /**< user-specific private data */
};

/**
 * @brief SPI adapter (bus controller) structure
 *
 * Represents an SPI master/slave bus controller.
 */
struct lt_spi_adapter_s{
	int  (*init)(struct lt_spi_adapter_s *adpt);         /**< initialize the SPI adapter */
	void (*configure)(struct lt_spi_adapter_s *adpt, struct lt_spi_cfg_s *cfg); /**< apply configuration */
	int  (*transfer)(struct lt_spi_adapter_s *adpt, struct lt_spi_msg_s *msg);  /**< execute transfer */
    cs_init_t   cs_init;    /**< chip select initialization function */
	cs_handle_t cs_take;    /**< chip select assert function */
	cs_handle_t cs_release; /**< chip select deassert function */
	struct lt_spi_dev_s *owner; /**< currently configured SPI device */
	void *user_data;            /**< user-specific private data */
	int   max_speed;            /**< maximum supported SPI speed in Hz */
	mutex_t lock;               /**< mutex for bus access synchronization */
};

/*  for spi adapter drivers */
/**
 * @brief Initialize the SPI subsystem
 *
 * @return 0 on success
 */
int  spi_init(void);

/**
 * @brief Register an SPI adapter (bus controller)
 *
 * @param adpt Pointer to the SPI adapter structure
 * @param port Port number to assign
 *
 * @return 0 on success, -1 if port already in use
 */
int  spi_adapter_register(struct lt_spi_adapter_s *adpt, int port);

/**
 * @brief Attach chip select control functions to an SPI adapter
 *
 * @param adpt    Pointer to the SPI adapter
 * @param init    Chip select initialization function
 * @param take    Chip select assert function
 * @param release Chip select deassert function
 */
void spi_adapter_attach_cs(struct lt_spi_adapter_s *adpt, cs_init_t init, cs_handle_t take, cs_handle_t release);

/*  for spi slave address drivers */
/**
 * @brief Register an SPI slave device
 *
 * @param spi_dev Pointer to the SPI device structure
 * @param name    Device name string
 * @param flags   Device flags
 *
 * @return 0 on success, -1 on failure
 */
int spi_device_register(struct lt_spi_dev_s *spi_dev, char *name, uint16_t flags);

/**
 * @brief Perform an SPI transfer
 *
 * @param dev Pointer to the SPI device
 * @param msg Pointer to the SPI message structure
 *
 * @return Number of bytes transferred on success, -1 on failure
 */
int spi_transfer(struct lt_dev_s *dev, struct lt_spi_msg_s *msg);

/**
 * @brief Configure an SPI device
 *
 * @param dev Pointer to the SPI device
 * @param cfg Pointer to the SPI configuration
 *
 * @return LT_OK on success, LT_ERR on failure
 */
lt_status spi_configure(struct lt_dev_s *dev, struct lt_spi_cfg_s *cfg);

/**
 * @brief Write data then read data in one SPI transaction (CS held)
 *
 * @param dev  Pointer to the SPI device
 * @param txbuf Transmit buffer
 * @param n_tx  Number of bytes to transmit
 * @param rxbuf Receive buffer
 * @param n_rx  Number of bytes to receive
 *
 * @return Number of bytes received on success
 */
int spi_write_then_read(struct lt_dev_s *dev, void *txbuf, unsigned n_tx,
		void *rxbuf, unsigned n_rx);

/**
 * @brief Write two blocks of data in one SPI transaction (CS held)
 *
 * @param dev    Pointer to the SPI device
 * @param txbuf1 First transmit buffer
 * @param n_tx1  Number of bytes in first block
 * @param txbuf2 Second transmit buffer
 * @param n_tx2  Number of bytes in second block
 *
 * @return Number of bytes transferred in second block on success
 */
int spi_write_then_write(struct lt_dev_s *dev, void *txbuf1, unsigned n_tx1,
		void *txbuf2, unsigned n_tx2);

/**
 * @brief SPI write convenience function
 *
 * @param dev  Pointer to the SPI device
 * @param buf  Transmit buffer
 * @param n_tx Number of bytes to transmit
 *
 * @return Number of bytes transferred on success
 */
int spi_write(struct lt_dev_s *dev, void *buf, unsigned n_tx);

/**
 * @brief SPI read convenience function
 *
 * @param dev  Pointer to the SPI device
 * @param buf  Receive buffer
 * @param n_rx Number of bytes to receive
 *
 * @return Number of bytes transferred on success
 */
int spi_read(struct lt_dev_s *dev, void *buf, unsigned n_rx);

#ifdef __cplusplus
}
#endif

#endif
