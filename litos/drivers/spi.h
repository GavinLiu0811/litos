#ifndef _SPI_H_
#define _SPI_H_

#include "device.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SPI_ADAPTER_NUM_MAX  5

#define LT_SPI_CPHA     (1<<0)                             /* bit[0]:CPHA, clock phase */
#define LT_SPI_CPOL     (1<<1)                             /* bit[1]:CPOL, clock polarity */
/**
 * At CPOL=0 the base value of the clock is zero
 *  - For CPHA=0, data are captured on the clock's rising edge (low��high transition)
 *    and data are propagated on a falling edge (high��low clock transition).
 *  - For CPHA=1, data are captured on the clock's falling edge and data are
 *    propagated on a rising edge.
 * At CPOL=1 the base value of the clock is one (inversion of CPOL=0)
 *  - For CPHA=0, data are captured on clock's falling edge and data are propagated
 *    on a rising edge.
 *  - For CPHA=1, data are captured on clock's rising edge and data are propagated
 *    on a falling edge.
 */
#define LT_SPI_LSB      (0<<2)                             /* bit[2]: 0-LSB */
#define LT_SPI_MSB      (1<<2)                             /* bit[2]: 1-MSB */

#define LT_SPI_MASTER   (0<<3)                             /* SPI master device */
#define LT_SPI_SLAVE    (1<<3)                             /* SPI slave device */

#define LT_SPI_MODE_0       (0 | 0)                        /* CPOL = 0, CPHA = 0 */
#define LT_SPI_MODE_1       (0 | LT_SPI_CPHA)              /* CPOL = 0, CPHA = 1 */
#define LT_SPI_MODE_2       (LT_SPI_CPOL | 0)              /* CPOL = 1, CPHA = 0 */
#define LT_SPI_MODE_3       (LT_SPI_CPOL | LT_SPI_CPHA)    /* CPOL = 1, CPHA = 1 */

#define LT_SPI_MODE_MASK    (LT_SPI_CPHA | LT_SPI_CPOL | LT_SPI_MSB)

#define LT_SPI_CS_HIGH  (1<<4)                             /* Chipselect active high */
#define LT_SPI_NO_CS    (1<<5)                             /* No chipselect */
#define LT_SPI_3WIRE    (1<<6)                             /* SI/SO pin shared */
#define LT_SPI_READY    (1<<7)                             /* Slave pulls low to pause */

typedef void (*cs_init_t)(void) ;
typedef void (*cs_handle_t)(int) ;

/**
 * SPI configuration structure
 */
struct lt_spi_cfg_s{
	int speed;
	int mode;
	int width;
};

/**
 * SPI message
 * Note: For data width > 8 bits, length represents the number of words, not bytes.
 * For 16-bit mode, length should be the number of 16-bit words to transfer.
 */
struct lt_spi_msg_s{
	unsigned char *send_buffer;
	unsigned char *recv_buffer;
	unsigned int   length;
	unsigned       cs_take:1;
	unsigned       cs_release:1;
};

struct lt_spi_dev_s{
	struct lt_dev_s dev;
	int  port;
    int  cs_id;
	struct lt_spi_cfg_s cfg;
	void *user_data;
};

struct lt_spi_adapter_s{
	int  (*init)(struct lt_spi_adapter_s *adpt);
	void (*configure)(struct lt_spi_adapter_s *adpt,struct lt_spi_cfg_s *cfg);
	int  (*transfer)(struct lt_spi_adapter_s *adpt,struct lt_spi_msg_s *msg);
    cs_init_t   cs_init;
	cs_handle_t cs_take;
	cs_handle_t cs_release;
	struct lt_spi_dev_s *owner;
	void *user_data;
	int   max_speed;
	mutex_t lock;
};

/*  for spi adapter drivers */
int  spi_init(void);
int  spi_adapter_register(struct lt_spi_adapter_s *adpt,int port);
void spi_adapter_attach_cs(struct lt_spi_adapter_s *adpt, cs_init_t init, cs_handle_t take, cs_handle_t release);

/*  for spi slave address drivers */
int spi_device_register(struct lt_spi_dev_s *spi_dev,char *name,uint16_t flags);
int spi_transfer(struct lt_dev_s *dev,struct lt_spi_msg_s *msg);
lt_status spi_configure(struct lt_dev_s *dev,struct lt_spi_cfg_s *cfg);

int spi_write_then_read(struct lt_dev_s *dev,void *txbuf, unsigned n_tx,
		void *rxbuf, unsigned n_rx);
int spi_write_then_write(struct lt_dev_s *dev,void *txbuf1, unsigned n_tx1,
		void *txbuf2, unsigned n_tx2);
int spi_write(struct lt_dev_s *dev,void *buf, unsigned n_tx);
int spi_read(struct lt_dev_s *dev,void *buf, unsigned n_rx);

#ifdef __cplusplus
}
#endif

#endif
