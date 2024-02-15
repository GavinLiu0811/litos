#include "spi.h"
#include "device_types.h"
#include "litos.h"
#include "string.h"
#include "lsh.h"

#define ICM_40607_WHOAMI_VALUE                   0x38
#define ICM_42688_WHOAMI_VALUE                   71U

#define TEMPERATURE_SENSITIVITY                   132.48f
#define TEMPERATURE_OFFSET                        25.f

#define ICM_BANK0_REG_DEVICE_CONFIG        0x11
#define ICM_BANK0_REG_INT_CONFIG           0x14                                              
#define ICM_BANK0_REG_FIFO_CONFIG          0x16                                        
#define ICM_BANK0_REG_TEMP_DATA1           0x1D
#define ICM_BANK0_REG_TEMP_DATA0           0x1E      
#define ICM_BANK0_REG_ACCEL_DATA_X1        0x1F  
#define ICM_BANK0_REG_ACCEL_DATA_X0        0x20  
#define ICM_BANK0_REG_ACCEL_DATA_Y1        0x21  
#define ICM_BANK0_REG_ACCEL_DATA_Y0        0x22  
#define ICM_BANK0_REG_ACCEL_DATA_Z1        0x23  
#define ICM_BANK0_REG_ACCEL_DATA_Z0        0x24  
#define ICM_BANK0_REG_GYRO_DATA_X1         0x25  
#define ICM_BANK0_REG_GYRO_DATA_X0         0x26
#define ICM_BANK0_REG_GYRO_DATA_Y1         0x27
#define ICM_BANK0_REG_GYRO_DATA_Y0         0x28
#define ICM_BANK0_REG_GYRO_DATA_Z1         0x29
#define ICM_BANK0_REG_GYRO_DATA_Z0         0x2A
#define ICM_BANK0_REG_INT_STATUS           0x2D
#define ICM_BANK0_REG_FIFO_COUNTH          0x2E
#define ICM_BANK0_REG_FIFO_COUNTL          0x2F
#define ICM_BANK0_REG_FIFO_DATA            0x30  
#define ICM_BANK0_REG_APEX_DATA0           0x31  
#define ICM_BANK0_REG_APEX_DATA1           0x32  
#define ICM_BANK0_REG_APEX_DATA2           0x33  
#define ICM_BANK0_REG_APEX_DATA3           0x34  
#define ICM_BANK0_REG_APEX_DATA4           0x35  
#define ICM_BANK0_REG_APEX_DATA5           0x36
#define ICM_BANK0_REG_INT_STATUS2          0x37  
#define ICM_BANK0_REG_INT_STATUS3          0x38  
#define ICM_BANK0_REG_SIGNAL_PATH_RESET    0x4B         
#define ICM_BANK0_REG_INTF_CONFIG0         0x4C
#define ICM_BANK0_REG_PWR_MGMT0            0x4E
#define ICM_BANK0_REG_GYRO_CONFIG0         0x4F
#define ICM_BANK0_REG_ACCEL_CONFIG0        0x50
#define ICM_BANK0_REG_GYRO_CONFIG1         0x51
#define ICM_BANK0_REG_GYRO_ACCEL_CONFIG0   0x52
#define ICM_BANK0_REG_ACCEL_CONFIG1        0x53
#define ICM_BANK0_REG_TMST_CONFIG          0x54
#define ICM_BANK0_REG_APEX_CONFIG0         0x56
#define ICM_BANK0_REG_SMD_CONFIG           0x57
#define ICM_BANK0_REG_FIFO_CONFIG1         0x5F
#define ICM_BANK0_REG_FIFO_CONFIG2         0x60
#define ICM_BANK0_REG_FIFO_CONFIG3         0x61                                                 
#define ICM_BANK0_REG_INT_CONFIG0          0x63                                                
#define ICM_BANK0_REG_INT_SOURCE0          0x65                                               
#define ICM_BANK0_REG_WHO_AM_I             0x75
#define ICM_BANK0_REG_REG_BANK_SEL         0x76

#define ICM_GYRO_FS_2000DPS                       0x00
#define ICM_GYRO_FS_1000DPS                       0x20
#define ICM_GYRO_FS_500DPS                        0x40
#define ICM_GYRO_FS_250DPS                        0x60
#define ICM_GYRO_FS_125DPS                        0x80
#define ICM_GYRO_FS_62_5DPS                       0xA0
#define ICM_GYRO_FS_31_25DPS                      0xC0
#define ICM_GYRO_FS_15_625DPS                     0xE0

#define ICM_GYRO_ODR_32KHZ                        0x01
#define ICM_GYRO_ODR_16KHZ                        0x02
#define ICM_GYRO_ODR_8KHZ                         0x03
#define ICM_GYRO_ODR_4KHZ                         0x04
#define ICM_GYRO_ODR_2KHZ                         0x05
#define ICM_GYRO_ODR_1KHZ                         0x06
#define ICM_GYRO_ODR_500HZ                        0x0F
#define ICM_GYRO_ODR_200HZ                        0x07
#define ICM_GYRO_ODR_100HZ                        0x08
#define ICM_GYRO_ODR_50HZ                         0x09
#define ICM_GYRO_ODR_25HZ                         0x0A
#define ICM_GYRO_ODR_12_5HZ                       0x0B

#define ICM40607_ACC_FS_16G                       0x00
#define ICM40607_ACC_FS_8G                        0x20
#define ICM40607_ACC_FS_4G                        0x40
#define ICM40607_ACC_FS_2G                        0x60

#define ICM_ACC_ODR_32KHZ                         0x01
#define ICM_ACC_ODR_16KHZ                         0x02
#define ICM_ACC_ODR_8KHZ                          0x03
#define ICM_ACC_ODR_4KHZ                          0x04
#define ICM_ACC_ODR_2KHZ                          0x05
#define ICM_ACC_ODR_1KHZ                          0x06
#define ICM_ACC_ODR_500HZ                         0x0F
#define ICM_ACC_ODR_200HZ                         0x07
#define ICM_ACC_ODR_100HZ                         0x08
#define ICM_ACC_ODR_50HZ                          0x09
#define ICM_ACC_ODR_25HZ                          0x0A
#define ICM_ACC_ODR_12_5HZ                        0x0B
#define ICM_ACC_ODR_6_25HZ                        0x0C
#define ICM_ACC_ODR_3_125HZ                       0x0D
#define ICM_ACC_ODR_1_5625HZ                      0x0E

#define TEMP_FILTER_BW_4KHZ                       0x00
#define TEMP_FILTER_BW_170HZ                      0x02
#define TEMP_FILTER_BW_82HZ                       0x04
#define TEMP_FILTER_BW_40HZ                       0x06
#define TEMP_FILTER_BW_20HZ                       0x08
#define TEMP_FILTER_BW_10HZ                       0x0A
#define TEMP_FILTER_BW_5HZ                        0x0B

#define ICM_GYRO_UI_FILTER_1ORD                   0x00
#define ICM_GYRO_UI_FILTER_2ORD                   0x04
#define ICM_GYRO_UI_FILTER_3ORD                   0x08

#define ICM_GYRO_DEC2_M2_1ORD                     0x00
#define ICM_GYRO_DEC2_M2_2ORD                     0x01
#define ICM_GYRO_DEC2_M2_3ORD                     0x02

#define ICM_ACC_UI_FILTER_1ORD                    0x00
#define ICM_ACC_UI_FILTER_2ORD                    0x08
#define ICM_ACC_UI_FILTER_3ORD                    0x18

#define ICM_ACC_DEC2_M2_1ORD                      0x00
#define ICM_ACC_DEC2_M2_2ORD                      0x01
#define ICM_ACC_DEC2_M2_3ORD                      0x02

#define ICM_INT_STATUS_BIT_FIFO_FULL_INT          0x02

#define ICM_FIFO_SIZE                             2048

struct imu_config_s{
	float acc_range;
	float gyro_range;
	float acc_scale;
	float gyro_scale;
};

// Packet 3
struct __attribute__((packed)) icm_fifo_packet_s  {
	uint8_t FIFO_Header;
	uint8_t ACCEL_DATA_X1;
	uint8_t ACCEL_DATA_X0;
	uint8_t ACCEL_DATA_Y1;
	uint8_t ACCEL_DATA_Y0;
	uint8_t ACCEL_DATA_Z1;
	uint8_t ACCEL_DATA_Z0;
	uint8_t GYRO_DATA_X1;
	uint8_t GYRO_DATA_X0;
	uint8_t GYRO_DATA_Y1;
	uint8_t GYRO_DATA_Y0;
	uint8_t GYRO_DATA_Z1;
	uint8_t GYRO_DATA_Z0;
	uint8_t temperature;  // Temperature[7:0]
	uint8_t timestamp_l;
	uint8_t timestamp_h;
};

struct __attribute__((packed)) icm_fifo_buffer_s{
    uint8_t int_status;
    uint8_t fifo_count_h;
    uint8_t fifo_count_l;
    struct icm_fifo_packet_s packets[ICM_FIFO_SIZE / sizeof(struct icm_fifo_packet_s)];
};


void icm40607_configure_accel(struct lt_dev_s *dev,uint32_t range)
{

}
    
void icm40607_configure_gyro(struct lt_dev_s *dev,uint32_t range)
{
    
}

void icm40607_configure_sample_rate(struct lt_dev_s *dev,int32_t sample_rate)
{
	
}

void icm40607_register_write(struct lt_dev_s *dev,uint8_t reg,uint8_t val)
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
	
	spi_transfer(dev,&msg);
}

void icm40607_register_read(struct lt_dev_s *dev,uint8_t reg,uint8_t *val)
{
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
	spi_transfer(dev,&msg);
    
    *val = recv_buffer[1];
}

void icm40607_multibytes_read(struct lt_dev_s *dev,uint8_t reg, uint8_t *buff, int32_t num)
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
	
	spi_transfer(dev,&msg);
}

uint16_t icm40607_FIFO_read_count(struct lt_dev_s *dev)
{
	// read FIFO count
	uint8_t fifo_count_buf[2];
    
    icm40607_multibytes_read(dev,ICM_BANK0_REG_FIFO_COUNTH,fifo_count_buf,2);

	return fifo_count_buf[0] << 16 | fifo_count_buf[1];
}

void icm40607_FIFO_reset(struct lt_dev_s *dev)
{
    uint8_t val;
	icm40607_register_read(dev,ICM_BANK0_REG_SIGNAL_PATH_RESET,&val);
    val |= 0x02;
    icm40607_register_write(dev,ICM_BANK0_REG_SIGNAL_PATH_RESET,val);
}

int32_t icm40607_FIFO_read(struct lt_dev_s *dev,struct icm_fifo_buffer_s *buffer, uint16_t samples)
{
    int32_t           i;
    volatile int32_t  transferd_size;
    volatile uint16_t valid_samples = 0;
    transferd_size = samples * sizeof(struct icm_fifo_buffer_s) + 3;

    if(transferd_size > ICM_FIFO_SIZE){
        transferd_size = ICM_FIFO_SIZE;
    }
   
	if (buffer->int_status & ICM_INT_STATUS_BIT_FIFO_FULL_INT) {
		icm40607_FIFO_reset(dev);
	}

	const uint16_t fifo_count_bytes = (buffer->fifo_count_h << 8 | buffer->fifo_count_l);
	const uint16_t fifo_count_samples = fifo_count_bytes / sizeof(struct icm_fifo_buffer_s);

	if (fifo_count_bytes >= ICM_FIFO_SIZE) {
        icm40607_FIFO_reset(dev);
	}
    
    samples = samples > fifo_count_samples ? fifo_count_samples : samples;

	for ( i = 0; i < samples; i++) {
		// With FIFO_ACCEL_EN and FIFO_GYRO_EN header should be 8’b_0110_10xx
		if((buffer->packets[i].FIFO_Header & 0x68) == 0x68){
            valid_samples++;
        }
	}
	return valid_samples;
}

int32_t icm40607_init(struct lt_dev_s *dev)
{
    uint8_t val = 0x00;
	icm40607_register_write(dev,ICM_BANK0_REG_DEVICE_CONFIG,0x01);
    lt_msleep(20);
    
    icm40607_register_read(dev,ICM_BANK0_REG_WHO_AM_I,&val);

    if(val == ICM_40607_WHOAMI_VALUE){
        lsh_printf("[DRV]ICM40607\r\n");
    }else if(val == ICM_42688_WHOAMI_VALUE){
        lsh_printf("[DRV]ICM42688\r\n");
    }else{
        lsh_printf("[DRV]id error:0x%02x\r\n",val);
        return -1;
    }
    
    icm40607_register_write(dev,ICM_BANK0_REG_FIFO_CONFIG,0xC0);
    
    /* fifo count is number of samples, NOT bytes */
    //icm40607_register_write(dev,ICM_BANK0_REG_INTF_CONFIG0,0x70);
    
    icm40607_register_write(dev,ICM_BANK0_REG_PWR_MGMT0,0x0F);
    icm40607_register_write(dev,ICM_BANK0_REG_GYRO_CONFIG0, ICM_GYRO_FS_2000DPS | ICM_GYRO_ODR_2KHZ);
    icm40607_register_write(dev,ICM_BANK0_REG_ACCEL_CONFIG0,ICM40607_ACC_FS_16G | ICM_ACC_ODR_2KHZ);
    
    /* keep acc and gyro config1 reg val as default value: 
          temperature filter bw is 4kHz
          acc and gyro ui filter order is 3rd order
          acc and gyro dec2 m2 order is 3rd order
          acc and gyro ui filter bw is max(400Hz,ORD) / 4
    */
    
    /* enable acc gyro temp packets to go to fifo */
    icm40607_register_write(dev,ICM_BANK0_REG_FIFO_CONFIG1,0x07);
    
    return 0;
}

int32_t icm40607_open(struct lt_dev_s *dev,uint16_t oflag)
{
    icm40607_FIFO_reset(dev);
	return 0;
}

int32_t icm40607_read(struct lt_dev_s *dev, void *buffer, int32_t size,int32_t pos)
{
    int32_t i;
    int32_t transferd_size;
    int32_t samples,valided_samples;
    struct imu_config_s *config = (struct imu_config_s *)dev->priv_data;
	struct imu_report_s *report = (struct imu_report_s *)buffer;
    struct icm_fifo_buffer_s icm_fifo;
    int16_t temp;
    
    
    if(size < sizeof(struct imu_report_s)){
        return -1;
    }
    memset(buffer,0x00,size);
    
    transferd_size = icm40607_FIFO_read_count(dev);
    samples = transferd_size / sizeof(struct icm_fifo_packet_s);
    
    icm40607_multibytes_read(dev,ICM_BANK0_REG_INT_STATUS,(uint8_t *)&icm_fifo,transferd_size + 3);
    valided_samples = 0;
  
    if (icm_fifo.int_status & ICM_INT_STATUS_BIT_FIFO_FULL_INT) {
        icm40607_FIFO_reset(dev);
    }
      
    for(i = 0;i < samples;i++){
        if((icm_fifo.packets[i].FIFO_Header & 0x68) == 0x68){
            valided_samples++;
            
            temp = icm_fifo.packets[i].ACCEL_DATA_X1 << 8 | icm_fifo.packets[i].ACCEL_DATA_X0;
            report->acc.data[0] += config->acc_scale * (float)(temp);
            temp = icm_fifo.packets[i].ACCEL_DATA_Y1 << 8 | icm_fifo.packets[i].ACCEL_DATA_Y0;
            report->acc.data[1] += config->acc_scale * (float)(temp);
            temp = icm_fifo.packets[i].ACCEL_DATA_Z1 << 8 | icm_fifo.packets[i].ACCEL_DATA_Z0;
            report->acc.data[2] += config->acc_scale * (float)(temp);
            temp = icm_fifo.packets[i].GYRO_DATA_X1 << 8 | icm_fifo.packets[i].GYRO_DATA_X0;
            report->gyro.data[0] += config->gyro_scale * (float)(temp);
            temp = icm_fifo.packets[i].GYRO_DATA_Y1 << 8 | icm_fifo.packets[i].GYRO_DATA_Y0;
            report->gyro.data[1] += config->gyro_scale * (float)(temp);
            temp = icm_fifo.packets[i].GYRO_DATA_Z1 << 8 | icm_fifo.packets[i].GYRO_DATA_Z0;
            report->gyro.data[2] += config->gyro_scale * (float)(temp);   

            report->acc.temperature += (float)((int8_t)(icm_fifo.packets[i].temperature)) * 0.5f + 25.f;
        }else{
            break;
        }
    }
    
    if(valided_samples > 0){
        for(i = 0;i < 3; i++){
            report->acc.data[i]  /= valided_samples;
            report->gyro.data[i] /= valided_samples;
        }
        report->acc.temperature  /= valided_samples;
        report->gyro.temperature /= valided_samples;
        return sizeof(struct imu_report_s);
    }

    return 0; 
}

struct lt_spi_dev_s  icm40607_spi_dev;
struct imu_config_s  icm40607_config;

struct lt_spi_dev_s  icm406072_spi_dev;
struct imu_config_s  icm406072_config;

void icm40607_register(void)
{
    icm40607_spi_dev.port      = 1;
    icm40607_spi_dev.cs_id     = 1;
    icm40607_spi_dev.cfg.mode  = LT_SPI_MODE_3 | LT_SPI_MSB;
    icm40607_spi_dev.cfg.speed = 20000000;
    icm40607_spi_dev.cfg.width = 8;
    
    icm40607_spi_dev.dev.init  = icm40607_init;
    icm40607_spi_dev.dev.open  = icm40607_open;
    icm40607_spi_dev.dev.read  = icm40607_read;
    
    icm40607_config.acc_range  = 16.0f;     /* G */
    icm40607_config.gyro_range = 2000.0f;  /* d/s */
    icm40607_config.acc_scale  = icm40607_config.acc_range *  9.8f / 32767.0f;
    icm40607_config.gyro_scale = icm40607_config.gyro_range  / 57.3f / 32767.0f;

    icm40607_spi_dev.dev.priv_data = &icm40607_config;

    spi_device_register(&icm40607_spi_dev,"icm40607",O_RDONLY);
}

