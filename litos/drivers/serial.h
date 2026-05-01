/**
 * @file          serial.h
 * @author        Gavin Liu
 * @version       v0.1
 * @brief         Generic serial device driver interface.
 *                Defines the serial device structure, configuration,
 *                ring buffer management, and registration API.
 *                Supports both interrupt-driven and DMA-based
 *                transmit/receive modes.
 *
 * Change Logs:
 * Date           Author       Notes
 * 2016-05-22     Gavin Liu    release
 */

#ifndef SERIAL_H_
#define SERIAL_H_

#include "device.h"
#include "stdbool.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Serial buffer sizes */
enum { SERIAL_BUFFER_LENGTH = 512, SERIAL_DMA_RX_BUFFER_LENGTH = 16, SERIAL_DMA_TX_BUFFER_LENGTH = 16 };

/** @brief Data bit width configuration */
enum { DATA_BITS_5 = 5, DATA_BITS_6 = 6, DATA_BITS_7 = 7, DATA_BITS_8 = 8, DATA_BITS_9 = 9 };

/** @brief Stop bit configuration */
enum { STOP_BITS_1 = 0, STOP_BITS_2 = 1, STOP_BITS_3 = 2, STOP_BITS_4 = 3 };

/** @brief Parity configuration */
enum { PARITY_NONE = 0, PARITY_ODD = 1, PARITY_EVEN = 2 };

/** @brief Bit order (LSB-first or MSB-first) */
enum { BIT_ORDER_LSB = 0, BIT_ORDER_MSB = 1 };

/** @brief NRZ encoding mode (normal or inverted) */
enum { NRZ_NORMAL = 0, NRZ_INVERTED = 1 };       /* Non Return to Zero : normal/inverted mode */

/** @brief Serial interrupt event types */
enum { SERIAL_INT_TXDONE = (uint8_t)0x01, SERIAL_INT_RXDONE = (uint8_t)0x02, SERIAL_INT_DMATXDONE = (uint8_t)0x03, SERIAL_INT_DMARXDONE = (uint8_t)0x04, SERIAL_INT_IDLE = (uint8_t)0x05 };

/**
 * @brief Serial ring buffer structure
 *
 * Circular buffer used for buffering serial transmit and receive data.
 */
struct serial_buffer_s
{
	volatile  int32_t   head;   /**< Index to the head [IN] index in the buffer */
	volatile  int32_t   tail;   /**< Index to the tail [OUT] index in the buffer */
	int32_t             size;   /**< The allocated size of the buffer */
	unsigned char       buffer[SERIAL_BUFFER_LENGTH]; /**< Pointer to the allocated buffer memory */
};

/**
 * @brief Serial port configuration structure
 *
 * Holds all configurable parameters for a serial port.
 */
struct lt_serial_cfg_s
{
	int32_t buad_rate                 ;   /**< Baud rate (e.g. 115200) */
    unsigned int data_bits               :4;  /**< Data bits: 5/6/7/8/9 */
    unsigned int stop_bits               :2;  /**< Stop bits: STOP_BITS_1/2 */
    unsigned int parity                  :2;  /**< Parity: PARITY_NONE/ODD/EVEN */
    unsigned int bit_order               :1;  /**< Bit order: BIT_ORDER_LSB/MSB */
    unsigned int invert                  :1;  /**< NRZ inversion: NRZ_NORMAL/INVERTED */
	unsigned int bufsz					:16; /**< Internal buffer size */
    unsigned int reserved                :6;  /**< Reserved for future use */
};

/** @brief Default serial configuration */
extern struct lt_serial_cfg_s serial_default_cfg;

/**
 * @brief Serial device structure
 *
 * Extends lt_dev_s with serial-specific fields: DMA support,
 * interrupt handlers, ring buffers, and configuration.
 */
struct lt_serial_s
{
	struct   lt_dev_s dev;                             /**< base device structure */
#ifdef CONFIG_SERIAL_TERMIOS
	/* Terminal control flags */

	tcflag_t             tc_iflag;     /**< Input modes */
	tcflag_t             tc_oflag;     /**< Output modes */
	tcflag_t             tc_lflag;     /**< Local modes */
#endif
	sem_t                tx_done_sem;  /**< semaphore for TX completion synchronization */
	bool    tx_dma_enabled;            /**< TX DMA mode enabled flag */
	bool    rx_dma_enabled;            /**< RX DMA mode enabled flag */

	struct serial_buffer_s recv_buffer; /**< receive ring buffer */
	struct serial_buffer_s send_buffer; /**< transmit ring buffer */
    
    uint8_t  dma_rx_buffer[SERIAL_DMA_RX_BUFFER_LENGTH]; /**< DMA RX DMA buffer */
    uint8_t  dma_tx_buffer[SERIAL_DMA_TX_BUFFER_LENGTH]; /**< DMA TX DMA buffer */

    /** @name Low-level hardware interface */
    /** @{ */
	int32_t (*init)(struct lt_serial_s *serial);               /**< hardware initialization */
    int32_t (*configure)(struct lt_serial_s *serial, struct lt_serial_cfg_s *cfg); /**< apply configuration */
    /** @} */

	/** @name Polling mode I/O */
	/** @{ */
    int32_t (*putc)(struct lt_serial_s *serial, unsigned char ch);  /**< transmit one character */
    int32_t (*getc)(struct lt_serial_s *serial, unsigned char *ch); /**< receive one character */
    /** @} */

	/** @name DMA mode operations */
	/** @{ */
    int32_t  (*dma_tx_start)(struct lt_serial_s *serial, int32_t size); /**< start DMA transmit */
    void     (*dma_tx_init)(struct lt_serial_s *serial);                /**< initialize DMA TX */
    void     (*dma_tx_disable)(struct lt_serial_s *serial);             /**< disable DMA TX */
    int32_t  (*dma_rx_get_data_length)(struct lt_serial_s *serial);     /**< get remaining DMA RX data length */
    void     (*dma_rx_init)(struct lt_serial_s *serial);                /**< initialize DMA RX */
    /** @} */
	int32_t   dma_read_ptr;          /**< DMA read pointer offset */
    
	struct lt_serial_cfg_s cfg;      /**< current serial configuration */
	
	/** @name Interrupt control */
	/** @{ */
	void (*enable_irq)(struct lt_serial_s *serial, int32_t irq);  /**< enable specific serial interrupt */
	void (*disable_irq)(struct lt_serial_s *serial, int32_t irq); /**< disable specific serial interrupt */
	/** @} */
	void *priv;         /**< private data used by the arch-specific logic */
};

/**
 * @brief Initialize a serial buffer structure
 *
 * @param buffer Pointer to the serial buffer to initialize
 */
void     serial_buffer_init(struct serial_buffer_s *buffer);

/**
 * @brief Write data into a serial buffer (producer side)
 *
 * @param buffer Pointer to the serial buffer
 * @param ch     Data to write
 * @param size   Number of bytes to write
 *
 * @return Number of bytes written
 */
int32_t  serial_buffer_put(struct serial_buffer_s *buffer, const unsigned char *ch, int32_t size);

/**
 * @brief Read data from a serial buffer (consumer side)
 *
 * @param buffer Pointer to the serial buffer
 * @param ch     Output buffer for read data
 * @param size   Maximum number of bytes to read
 *
 * @return Number of bytes read, -1 if buffer is corrupted
 */
int32_t  serial_buffer_get(struct serial_buffer_s *buffer, unsigned char *ch, int32_t size);

/**
 * @brief Register a serial device to the system
 *
 * Initializes the device operations and prepares DMA if configured.
 *
 * @param serial Pointer to the serial device structure
 * @param name   Device name string
 * @param flag   Device flags (combination of LT_DEVICE_FLAG_*)
 *
 * @return 0 on success, -1 on failure
 */
int32_t  serial_device_register(struct lt_serial_s *serial, char *name, uint16_t flag);

/**
 * @brief Unregister a serial device from the system
 *
 * @param serial Pointer to the serial device to unregister
 * @param name   Device name string
 * @param flag   Device flags
 */
void     serial_device_unregister(struct lt_serial_s *serial, char *name, uint16_t flag);

/**
 * @brief Serial interrupt service routine
 *
 * Must be called from the hardware ISR to handle serial events.
 *
 * @param serial Pointer to the serial device
 * @param event  Event type (SERIAL_INT_*)
 */
void     serial_isr(struct lt_serial_s *serial, int32_t event);

#ifdef __cplusplus
}
#endif

#endif
