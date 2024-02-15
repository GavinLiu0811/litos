#include "spi.h"
#include "litos.h"
#include "device_types.h"

#define SPL06_ADDR_PSR_B2	0x00
#define SPL06_ADDR_PSR_B1	0x01
#define SPL06_ADDR_PSR_B0	0x02

#define SPL06_ADDR_TMP_B2	0x03
#define SPL06_ADDR_TMP_B1	0x04
#define SPL06_ADDR_TMP_B0	0x05

#define SPL06_ADDR_PRS_CFG	0x06
#define SPL06_ADDR_TMP_CFG	0x07
#define SPL06_ADDR_MEAS_CFG	0x08
#define SPL06_ADDR_CFG_REG	0x09

#define SPL06_ADDR_INT_STS	0x0A
#define SPL06_ADDR_FIFO_STS	0x0B

#define SPL06_ADDR_RESET	0x0C
#define SPL06_ADDR_ID		0x0D
#define SPL06_ADDR_COEF		0x10

/* SPL06001 Registers addresses */
#define SPL06001_US 		1000 /*   1 ms */
#define SPL06001_SAMPLE_INTERVAL 10000 /*  10 ms */

#define SPL06_T_MIN		-40.0f		//degreeC
#define SPL06_T_MAX		85.0f		//degreeC
#define SPL06_P_MIN		300.0f		//Pa
#define SPL06_P_MAX		120000.0f	//Pa
#define SPL06_SELFTEST_DEPTH	20
#define SPL06_P_VAR_NOISE	5.0f

#define TEMPERATURE_SENSOR  	0
#define PRESSURE_SENSOR     	1


typedef enum
{
	OR_1_TIMES = 0,		//3.6ms, 5Pa
	OR_2_TIMES,		    //5.2ms, 2.5Pa<x<5Pa
	OR_4_TIMES,		    //8.4ms, 2.5Pa
	OR_8_TIMES,		    //14.8ms, 1.2Pa<x<2.5Pa
	OR_16_TIMES,		//27.6ms, 1.2Pa
	OR_32_TIMES,		//53.2ms, 0.9Pa
	OR_64_TIMES,		//104.4ms, 0.5Pa
	OR_128_TIMES,		//206.8ms, <0.5Pa
	OR_MAX = OR_128_TIMES,
}CversamplingRate_e;

typedef enum
{
	MR_1_PR_SEC = 0, 	// 1 measurements pr.sec
	MR_2_PR_SEC,
	MR_4_PR_SEC,
	MR_8_PR_SEC,
	MR_16_PR_SEC,
	MR_32_PR_SEC,
	MR_64_PR_SEC,
	MR_128_PR_SEC,
	MR_MAX = MR_128_PR_SEC,
}MeasurementRate_e;

struct spl06_coef_s {
	int16_t c0;
	int16_t c1;
	int32_t c00;
	int32_t c10;
	int16_t c01;
	int16_t c11;
	int16_t c20;
	int16_t c21;
	int16_t c30;
};

struct spl06_data_t
{
	struct spl06_coef_s		coef;
	int32_t 	i32kp;
	int32_t 	i32kt;
    int32_t     adc_t;
    uint8_t     adc_t_inited;
};

static const uint32_t SPL06_kScaleFactors[]= {524288, 1572864, 3670016, 7864320, 253952, 516096, 1040384, 2088960};



int32_t spl06_register_write(struct lt_dev_s *dev,uint8_t reg,uint8_t val)
{
	struct lt_spi_msg_s msg;
    uint8_t send_buffer[2];
    uint8_t recv_buffer[2];
	
	msg.recv_buffer = recv_buffer;
	msg.send_buffer = send_buffer;
	msg.length      = 2;
	msg.cs_release  = 1;
	msg.cs_take     = 1;
    
    send_buffer[0] = reg;
    send_buffer[1] = val;
	
	return spi_transfer(dev,&msg);
}

int32_t spl06_register_read(struct lt_dev_s *dev,uint8_t reg,uint8_t *val)
{
    int32_t ret;
	struct lt_spi_msg_s msg;
    uint8_t send_buffer[2];
    uint8_t recv_buffer[2];
	
	msg.recv_buffer = recv_buffer;
	msg.send_buffer = send_buffer;
	msg.length      = 2;
	msg.cs_release  = 1;
	msg.cs_take     = 1;
    
    send_buffer[0] = (0x80 | reg);
    send_buffer[1] = 0x00;
    recv_buffer[0] = 0x00;
    recv_buffer[1] = 0x00;
	ret = spi_transfer(dev,&msg);
    
    *val = recv_buffer[1];
    return ret;
}

int32_t spl06_read_multi(struct lt_dev_s *dev,uint8_t reg, uint8_t *buff, int32_t num)
{
	uint8_t cmd = (0x80 | reg);
	struct lt_spi_msg_s msg;
	
	msg.recv_buffer = NULL;
	msg.send_buffer = &cmd;
	msg.length      = 1;
	msg.cs_take     = 1;
	msg.cs_release  = 0;
    
	spi_transfer(dev,&msg);
    
	msg.recv_buffer = buff;
	msg.send_buffer = NULL;
	msg.length      = num;
	msg.cs_take     = 0;
	msg.cs_release  = 1;
	
	return spi_transfer(dev,&msg);
}

int32_t spl06_read_coef(struct lt_dev_s *dev)
{
    int32_t i;
    struct spl06_data_t *_spl06_data = (struct spl06_data_t *)dev->priv_data;

	uint8_t coef_or = 0;
	uint8_t coef_buf[18] = { 0};

	int32_t ret = spl06_read_multi(dev,SPL06_ADDR_COEF, coef_buf, sizeof(coef_buf));
	if(ret < 1)
	{
		return -1;
	}

	for ( i = 0; i < 18; i++)
	{
		coef_or |= coef_buf[i];
	}

	if (coef_or == 0) 
	{
		ret = -1;
	}
	else
	{
		_spl06_data->coef.c0 = (int16_t) (((coef_buf[0]<<4)&0x0FF0) | (((coef_buf[1]>>4)&0x0F)&0x00FF));
		_spl06_data->coef.c0 = (_spl06_data->coef.c0&0x0800) ? (0xF000|_spl06_data->coef.c0) : _spl06_data->coef.c0;

		_spl06_data->coef.c1 = (int16_t)((((coef_buf[1]&0x0F)<<8)&0x0F00) | (coef_buf[2]&0x00FF));
		_spl06_data->coef.c1 = (_spl06_data->coef.c1&0x0800) ? (0xF000|_spl06_data->coef.c1) : _spl06_data->coef.c1;

		_spl06_data->coef.c00 = (int32_t)(((coef_buf[3]<<12)&0x000FF000)|((coef_buf[4]<<4)&0x00000FF0)|((coef_buf[5]>>4)&0x0000000F));
		_spl06_data->coef.c00 = (_spl06_data->coef.c00&0x080000) ? (0xFFF00000|_spl06_data->coef.c00) : _spl06_data->coef.c00;

		_spl06_data->coef.c10 = (int32_t)((((coef_buf[5]&0x0F)<<16)&0x000F0000) | (( coef_buf[6]<<8)&0x0000FF00 ) | (coef_buf[7]&0x000000FF));
		_spl06_data->coef.c10 = (_spl06_data->coef.c10&0x080000) ? (0xFFF00000|_spl06_data->coef.c10) : _spl06_data->coef.c10;

		_spl06_data->coef.c01 = (int16_t)(((coef_buf[8]<<8)&0xFF00) | (coef_buf[9]&0x00FF));

		_spl06_data->coef.c11 = (int16_t)(((coef_buf[10]<<8)&0xFF00) | (coef_buf[11]&0x00FF));

		_spl06_data->coef.c20 = (int16_t)(((coef_buf[12]<<8)&0xFF00) | (coef_buf[13]&0x00FF));

		_spl06_data->coef.c21 = (int16_t)(((coef_buf[14]<<8)&0xFF00) | (coef_buf[15]&0x00FF));

		_spl06_data->coef.c30 = (int16_t)(((coef_buf[16]<<8)&0xFF00) | (coef_buf[17]&0x00FF));
	}
    
	return ret;
}

int32_t spl06_set_rate(struct lt_dev_s *dev,uint8_t type, MeasurementRate_e smpl_rate, CversamplingRate_e oversmpl_rate)
{
	int32_t res = 0;
	uint8_t reg = 0;
	uint8_t temp_reg = 0;
	uint32_t temp_kpkt = SPL06_kScaleFactors[OR_1_TIMES]; // default voersampling
    struct spl06_data_t *_spl06_data = (struct spl06_data_t *)dev->priv_data;

	reg |= (smpl_rate << 4);						//6:4 bit
	reg |= oversmpl_rate;							//3:0 bit
	temp_kpkt = SPL06_kScaleFactors[oversmpl_rate];

	if(type == PRESSURE_SENSOR)
	{
		_spl06_data->i32kp = temp_kpkt;
		spl06_register_write(dev,SPL06_ADDR_PRS_CFG, reg);
		if(oversmpl_rate > OR_8_TIMES)
		{
			res += spl06_register_read(dev,SPL06_ADDR_CFG_REG, &reg);
			temp_reg = reg | 0x04;
			res += spl06_register_write(dev,SPL06_ADDR_CFG_REG, temp_reg);
		}
	}
	if(type == TEMPERATURE_SENSOR)
	{
		_spl06_data->i32kt = temp_kpkt;
		temp_reg = reg | 0x80;
		res += spl06_register_write(dev,SPL06_ADDR_TMP_CFG, temp_reg);//Using mems temperature
		if(oversmpl_rate > OR_8_TIMES)
		{
			res += spl06_register_read(dev,SPL06_ADDR_CFG_REG, &reg);
			temp_reg = reg | 0x08;
			res += spl06_register_write(dev,SPL06_ADDR_CFG_REG, temp_reg);
		}
	}
	return res;
}

int32_t spl06_open(struct lt_dev_s *dev,uint16_t oflag)
{
  return 0;
}

int32_t spl06_init(struct lt_dev_s *dev)
{
	int32_t ret = 0;
	uint8_t reg = 0, i = 0;

	lt_msleep(1000);
	spl06_register_write(dev,SPL06_ADDR_RESET, 0x89);	
	lt_msleep(200);
	spl06_register_read(dev,SPL06_ADDR_ID, &reg); 
	if (reg != 0x10){
		return -1;
	}
  
	ret = spl06_register_read(dev,SPL06_ADDR_MEAS_CFG, &reg);
	if(ret == 0)
	{
		return -1;
	}
    
	while((reg & 0xC0) != 0xC0)
	{
		spl06_register_read(dev,SPL06_ADDR_MEAS_CFG, &reg);
		if(++i >= 100)	//wait for 500ms;
		{
			return -1;
		}
		lt_msleep(50);
	}

    lt_msleep(100);							//Wait 40ms for Measurement Configuration register ready.
    ret = spl06_read_coef(dev);

    if(ret < 1){
        return -1;
    }
    
    ret |= spl06_set_rate(dev,TEMPERATURE_SENSOR, MR_4_PR_SEC, OR_4_TIMES);
    ret |= spl06_set_rate(dev,PRESSURE_SENSOR, MR_128_PR_SEC, OR_32_TIMES);
    reg = 0x07;
    ret |= spl06_register_write(dev,SPL06_ADDR_MEAS_CFG, reg);				//background mode,Continuous pressure and temperature measurement
    
	return 0;
}

int32_t spl06_read(struct lt_dev_s *dev, void *buffer, int32_t size,int32_t pos)
{
    int32_t ret;
    uint8_t status = 0;
    uint8_t buf[6] = {0};
    int32_t adc_t = 0, adc_p = 0;
    float temperature = 0.0f, pressure = 0.0f;
    struct spl06_data_t *_spl06_data = (struct spl06_data_t *)dev->priv_data;
    struct baro_report_s *report = (struct baro_report_s *)buffer;

    ret = spl06_register_read(dev,SPL06_ADDR_MEAS_CFG, &status);
    if (ret < 0){
        return -1;
    }

    if ((status&0x30) == 0x30){
        ret = spl06_read_multi(dev,SPL06_ADDR_PSR_B2, buf, 6);
        if (ret < 0){
            return -1;
        }

        adc_p = (int32_t)buf[0]<<16 | (int32_t)buf[1]<<8 | (int32_t)buf[2];
        adc_p = (adc_p&0x800000) ? (0xFF000000|adc_p) : adc_p;

        adc_t = (int32_t)buf[3]<<16 | (int32_t)buf[4]<<8 | (int32_t)buf[5];
        adc_t = (adc_t&0x800000) ? (0xFF000000|adc_t) : adc_t;

        _spl06_data->adc_t = adc_t;
        
        if(_spl06_data->i32kt != 0){
            float t_raw_sc = adc_t / (float)_spl06_data->i32kt;
            temperature = _spl06_data->coef.c0 * 0.5f + _spl06_data->coef.c1 * t_raw_sc;
        }

        if((_spl06_data->i32kt) != 0 && (_spl06_data->i32kp != 0)){
            float f_tsc = adc_t / (float)_spl06_data->i32kt;
            float f_psc = adc_p / (float)_spl06_data->i32kp;

            float qua2 = _spl06_data->coef.c10 + f_psc * (_spl06_data->coef.c20 + f_psc* _spl06_data->coef.c30);
            float qua3 = f_tsc * f_psc * (_spl06_data->coef.c11 + f_psc * _spl06_data->coef.c21);

            pressure = _spl06_data->coef.c00 + f_psc * qua2 + f_tsc * _spl06_data->coef.c01 + qua3;
        }

        report->temperature = temperature;
        report->pressure    = pressure;

        return sizeof(struct baro_report_s);
    }else if ((status & 0x20) == 0x20)
	{
		ret = spl06_read_multi(dev, SPL06_ADDR_TMP_B2, buf, 3);

		adc_t = (int32_t)buf[0] << 16 | (int32_t)buf[1] << 8 | (int32_t)buf[2];
		adc_t = (adc_t & 0x800000) ? (0xFF000000 | adc_t) : adc_t;

		_spl06_data->adc_t = adc_t;

		if (_spl06_data->i32kt != 0)
		{
			float t_raw_sc = adc_t / (float)_spl06_data->i32kt;
			temperature = _spl06_data->coef.c0 * 0.5f + _spl06_data->coef.c1 * t_raw_sc;
		}

		if ((temperature >= SPL06_T_MIN) && (temperature <= SPL06_T_MAX))
		{
			report->temperature = temperature;
			_spl06_data->adc_t_inited = 1;
			return sizeof(float);
		}
		return 0;
	}else if ((status & 0x10) == 0x10){
		ret = spl06_read_multi(dev, SPL06_ADDR_PSR_B2, buf, 3);
		if (ret < 0)
		{
			return -1;
		}

		adc_p = (int32_t)buf[0] << 16 | (int32_t)buf[1] << 8 | (int32_t)buf[2];
		adc_p = (adc_p & 0x800000) ? (0xFF000000 | adc_p) : adc_p;

		adc_t = _spl06_data->adc_t;

		if (_spl06_data->i32kt != 0)
		{
			float t_raw_sc = adc_t / (float)_spl06_data->i32kt;
			temperature = _spl06_data->coef.c0 * 0.5f + _spl06_data->coef.c1 * t_raw_sc;
		}

		if ((_spl06_data->i32kt) != 0 && (_spl06_data->i32kp != 0) && (_spl06_data->adc_t_inited == 1))
		{
			float f_tsc = adc_t / (float)_spl06_data->i32kt;
			float f_psc = adc_p / (float)_spl06_data->i32kp;

			float qua2 = _spl06_data->coef.c10 + f_psc * (_spl06_data->coef.c20 + f_psc * _spl06_data->coef.c30);
			float qua3 = f_tsc * f_psc * (_spl06_data->coef.c11 + f_psc * _spl06_data->coef.c21);

			pressure = _spl06_data->coef.c00 + f_psc * qua2 + f_tsc * _spl06_data->coef.c01 + qua3;

			if ((pressure >= SPL06_P_MIN) && (pressure <= SPL06_P_MAX))
			{
				report->temperature = temperature;
				report->pressure = pressure;
				return sizeof(struct baro_report_s);
			}
		}
		return 0;
	}
    
  
  return 0;
}

struct lt_spi_dev_s spl06;
struct spl06_data_t spl06_data;

int32_t spl06_spi_register(void)
{
    spl06.port      = 1;
    spl06.cs_id     = 2;
    spl06.cfg.mode  = LT_SPI_MODE_1 | LT_SPI_MSB;
    spl06.cfg.speed = 2000000;
    spl06.cfg.width = 8;

	spl06.dev.init  = spl06_init;
	spl06.dev.open  = spl06_open;
	spl06.dev.read  = spl06_read;
	spl06.dev.write = NULL;
	spl06.dev.ioctl = NULL;
    spl06.dev.close = NULL;
    spl06.dev.priv_data = &spl06_data;
	
	return spi_device_register(&spl06,"spl06",O_RDWR | LT_DEVICE_FLAG_STANDALONE);
}

