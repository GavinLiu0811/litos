#include "i2c.h"
#include <stdbool.h>
#include <stdint.h>
#include "device_types.h"
#include "litos.h"

#define VEML6040_I2C_ADDRESS   0x10

#define VEML_REG_CONFIG      0x00
#define VEML_REG_R_DATA      0x08
#define VEML_REG_G_DATA      0x09
#define VEML_REG_B_DATA      0x0A
#define VEML_REG_W_DATA      0x0B

#define VEML_BIT_IT_40MS     0x00
#define VEML_BIT_IT_80MS     0x10
#define VEML_BIT_IT_160MS    0x20
#define VEML_BIT_IT_320MS    0x30
#define VEML_BIT_IT_640MS    0x40
#define VEML_BIT_IT_1280MS   0x50

#define VEML_BIT_TRIG        0x04

#define VEML_BIT_MODE_AUTO   0x00
#define VEML_BIT_MODE_FORCE  0x01

#define VEML_BIT_COLOR_EN    0x00
#define VEML_BIT_COLOR_DIS   0x01

int32_t veml6040_init(struct lt_dev_s *dev)
{
	uint8_t command[2] = {0};
    command[0] = VEML_BIT_IT_40MS | 0x06;   

	if(lt_i2c_write_to_addr(dev, VEML_REG_CONFIG, &command, 2) > 0){
    	return 0;
	}
		
	return -1;
}

int32_t veml6040_open(struct lt_dev_s *dev, uint16_t oflag)
{
	return 0;
}

int32_t veml6040_read(struct lt_dev_s *dev, void *buffer, int32_t size,int32_t pos)
{
	struct brightness_report_s *report = (struct brightness_report_s *)buffer;
	
	if(size < sizeof(struct brightness_report_s)){
		return -1;
	}

	uint16_t ret;
    uint8_t  buf[2];
    
    lt_i2c_read_from_addr(dev, VEML_REG_R_DATA, buf, 2);
    ret = (buf[1] << 8) | buf[0];

	report->b[0] = (float)ret;

	lt_i2c_read_from_addr(dev, VEML_REG_G_DATA, buf, 2);
    ret = (buf[1] << 8) | buf[0];

	report->b[1] = (float)ret;

	lt_i2c_read_from_addr(dev, VEML_REG_B_DATA, buf, 2);
    ret = (buf[1] << 8) | buf[0];

	report->b[2] = (float)ret;

	lt_i2c_read_from_addr(dev, VEML_REG_W_DATA, buf, 2);

    ret = (buf[1] << 8) | buf[0];

	report->b[3] = (float)ret;

	buf[0] = VEML_BIT_IT_40MS | 0x06;   
	buf[1] = 0;

	lt_i2c_write_to_addr(dev, VEML_REG_CONFIG, &buf, 2);

    return sizeof(struct brightness_report_s);
}


struct lt_i2c_dev_s veml6040;
	
int32_t veml6040_register(void)
{
	veml6040.port	   = 0;
	veml6040.address   = VEML6040_I2C_ADDRESS;
	veml6040.cfg.flags = LT_I2C_WR | LT_I2C_RD;
	veml6040.cfg.speed = 20000;
	veml6040.cfg.width = 8;

	veml6040.dev.init  = veml6040_init;
	veml6040.dev.open  = veml6040_open;
	veml6040.dev.read  = veml6040_read;

	return i2c_device_register(&veml6040, "veml6040", O_RDONLY | LT_DEVICE_FLAG_STANDALONE);
};

