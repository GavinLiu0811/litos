#ifndef _I2C_H_
#define _I2C_H_


#include "device.h"

#ifdef __cplusplus
extern "C" {
#endif


#define I2C_ADAPTER_NUM_MAX  5
#define LT_I2C_MSG_LEN_MAX   256

#define LT_I2C_WR                0x0000
#define LT_I2C_RD               (1u << 0)
#define LT_I2C_ADDR_10BIT       (1u << 2)  /* this is a ten bit chip address */
#define LT_I2C_NO_START         (1u << 4)
#define LT_I2C_IGNORE_NACK      (1u << 5)
#define LT_I2C_NO_READ_ACK      (1u << 6)  /* when I2C reading, we do not ACK */

/**
 * I2C configuration structure
 */
struct lt_i2c_cfg_s{
	int32_t speed;
	int32_t width;
  uint16_t flags;
};

/**
 * I2C message
 */
struct lt_i2c_msg_s{
    uint16_t addr;
    unsigned char *buff;
    int32_t flags;
    int32_t length;
};

struct lt_i2c_dev_s{
    struct lt_dev_s dev;
    int32_t  port;
    unsigned short address;
    struct lt_i2c_cfg_s cfg;
    void *user_data;
};

struct lt_i2c_adapter_s{
    int32_t  (*init)(struct lt_i2c_adapter_s *adpt);
    int32_t  (*configure)(struct lt_i2c_adapter_s *adpt,struct lt_i2c_cfg_s *cfg);
    int32_t  (*transfer)(struct lt_i2c_adapter_s *adpt,struct lt_i2c_msg_s *msg,int32_t num);
    struct lt_i2c_dev_s *owner;
    void *user_data;
    mutex_t lock;
};

/*  for i2c adapter drivers */
void i2c_init(void);
int32_t  i2c_adapter_register(struct lt_i2c_adapter_s *adpt,int32_t port);

/*  for i2c slave address drivers */
int32_t  i2c_device_register(struct lt_i2c_dev_s *i2c_dev,char *name,uint16_t flags);
int32_t  i2c_transfer(struct lt_dev_s *dev,struct lt_i2c_msg_s *msg,int32_t num);
lt_status i2c_configure(struct lt_dev_s *dev,struct lt_i2c_cfg_s *cfg);

int32_t lt_i2c_master_send(struct lt_dev_s *dev,uint8_t *buffer,int32_t size);
int32_t lt_i2c_master_recv(struct lt_dev_s *dev,uint8_t *buffer,int32_t size);
int32_t lt_i2c_read_from_addr(struct lt_dev_s *dev,uint8_t addr,uint8_t *buffer,int32_t size);
int32_t lt_i2c_write_to_addr(struct lt_dev_s *dev,uint8_t addr,uint8_t *buffer,int32_t size);

#ifdef __cplusplus
}
#endif

#endif
