#include "i2c.h"
#include <stdbool.h>
#include <stdint.h>
#include <device_types.h>
#include "litos.h"
#include "lsh_cmd.h"

#define QMC5883_I2C_ADDRESS     0x0D
#define QMC5883_DATA_X_LSB_REG	0x00
#define QMC5883_CONTROL_REG		0x09
#define QMC5883_RESET_REG		0x0B
#define QMC5883_ID_REG			0x0D
#define QMC5883_ID_VAL	        0xFF

int32_t qmc5883_init(struct lt_dev_s *dev)
{
	int i;
	unsigned char id,reg_val;

	lt_msleep(50);
	lt_i2c_read_from_addr(dev,QMC5883_ID_REG,&id,1);
	lt_msleep(50);
	lt_i2c_read_from_addr(dev,QMC5883_ID_REG,&id,1);
	lt_msleep(50);
	lt_i2c_read_from_addr(dev,QMC5883_ID_REG,&id,1);
	lsh_printf("[QMC5883]ID = 0x%02x(%d)\r\n",id,id);
	if(id != QMC5883_ID_VAL){
		return -1;
	}

	reg_val = 0x01;
	lt_i2c_write_to_addr(dev,QMC5883_RESET_REG,&reg_val,1);
	reg_val = 0x40;
	lt_i2c_write_to_addr(dev,0x20,&reg_val,1);

	reg_val = 0x01;
	lt_i2c_write_to_addr(dev,0x21,&reg_val,1);

	//OSR=512,RNG=+/-2G,ODR=200Hz,MODE= continuous
	reg_val = 0x0D;
	lt_i2c_write_to_addr(dev,QMC5883_CONTROL_REG,&reg_val,1);
	
	for(i = 0, reg_val = 0; i < 20; i++){
		lt_msleep(5);
		lt_i2c_read_from_addr(dev,QMC5883_CONTROL_REG,&reg_val,1);
		if(reg_val == 0x0D){
			lsh_printf("[QMC5883] device inited\r\n");
			return 0;
		}
	}
		
	return -1;
}

int32_t qmc5883_open(struct lt_dev_s *dev, uint16_t oflag)
{
	unsigned char id;

	lt_i2c_read_from_addr(dev,QMC5883_ID_REG,&id,1);

	if(id != QMC5883_ID_VAL){
		return -1;
	}

	return 0;
}

int32_t qmc5883_read(struct lt_dev_s *dev, void *buffer, int32_t size,int32_t pos)
{
	struct mag_report_s *report = (struct mag_report_s *)buffer;
	uint8_t buf[6];
	int16_t temp;
	
	if(size < sizeof(struct mag_report_s)){
		return -1;
	}

	if(lt_i2c_read_from_addr(dev,QMC5883_DATA_X_LSB_REG,buf,6) > 0){
		temp = ((int16_t)buf[1] << 8) | buf[0];
		report->data[0] = (float)temp * 0.12207f;
		temp = ((int16_t)buf[3] << 8) | buf[2];
		report->data[1] = (float)temp * 0.12207f;
		temp = ((int16_t)buf[5] << 8) | buf[4];
		report->data[2] = (float)temp * 0.12207f;
		
		return size;
	}	

	return 0;
}

int32_t qmc5883_write(struct lt_dev_s *dev, const void *buffer, int32_t size,int32_t pos)
{
	return size;
}

int32_t qmc5883_ioctl(struct lt_dev_s *dev, uint32_t cmd, void *args)
{
	return 0;
}

int32_t qmc5883_close(struct lt_dev_s *dev)
{
	/* we can sleep mpu6050 here for saving power */
	return 0;
}

struct lt_i2c_dev_s qmc5883;
	
int32_t qmc5883_register(void)
{
	qmc5883.port	  = 1;
	qmc5883.address   = QMC5883_I2C_ADDRESS;
	qmc5883.cfg.flags = LT_I2C_WR | LT_I2C_RD;
	qmc5883.cfg.speed = 100000;
	qmc5883.cfg.width = 8;

	qmc5883.dev.init  = qmc5883_init;
	qmc5883.dev.open  = qmc5883_open;
	qmc5883.dev.close = qmc5883_close;
	qmc5883.dev.read  = qmc5883_read;
	qmc5883.dev.write = qmc5883_write;
	qmc5883.dev.ioctl = qmc5883_ioctl;

	return i2c_device_register(&qmc5883,"qmc5883",O_RDWR | LT_DEVICE_FLAG_STANDALONE);
};

