#include "i2c.h"
#include <stdbool.h>
#include <stdint.h>
#include "device_types.h"
#include "litos.h"

#define LM75BD_I2C_ADDRESS 0x48

#define LM75BD_REG_TEMP    0x00
#define LM75BD_REG_CONF    0x01
#define LM75BD_REG_THYST   0x02
#define LM75BD_REG_TOS     0x03

int32_t lm75bd_init(struct lt_dev_s *dev)
{
	unsigned char  buf;
    buf = 0x00;

	if(lt_i2c_read_from_addr(dev, LM75BD_REG_CONF, &buf, 1) > 0){
		lsh_printf("lm75 detected\r\n");
		return 0;
	}

	lsh_printf("lm75 init failed\r\n");
	return -1;
}

int32_t lm75bd_open(struct lt_dev_s *dev, uint16_t oflag)
{
	unsigned char id;

	return 0;
}

int32_t lm75bd_read(struct lt_dev_s *dev, void *buffer, int32_t size,int32_t pos)
{
	struct temperature_report_s *report = (struct temperature_report_s *)buffer;
	
	if(size < sizeof(struct temperature_report_s)){
		return -1;
	}

	unsigned short sensor_result = 0;
    unsigned char  buf[2] = {0};

	if(lt_i2c_read_from_addr(dev,LM75BD_REG_TEMP,&buf,2) > 0){
		sensor_result = (buf[0] << 8) | buf[1];
    	sensor_result = sensor_result >> 5;

		if((sensor_result & 0x0400) != 0){
			report->temperature =  -(~(sensor_result & 0x03FF) + 1) * 0.125f;
		}else{
			report->temperature =  (float)sensor_result * 0.125f;
		}
		return sizeof(struct temperature_report_s);
	}
    
	return 0;
}

struct lt_i2c_dev_s lm75bd;
	
int32_t lm75bd_register(void)
{
	lm75bd.port	     = 0;
	lm75bd.address   = LM75BD_I2C_ADDRESS;
	lm75bd.cfg.flags = LT_I2C_WR | LT_I2C_RD;
	lm75bd.cfg.speed = 15000;
	lm75bd.cfg.width = 8;

	lm75bd.dev.init  = lm75bd_init;
	lm75bd.dev.open  = lm75bd_open;
	lm75bd.dev.read  = lm75bd_read;

	return i2c_device_register(&lm75bd,"lm75bd",O_RDWR | LT_DEVICE_FLAG_STANDALONE);
};