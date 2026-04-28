#include "i2c.h"

static struct lt_i2c_adapter_s *i2c_adapter_list[I2C_ADAPTER_NUM_MAX];

void i2c_init(void)
{
    int i;
    lt_enter_critical();
    for(i = 0;i < I2C_ADAPTER_NUM_MAX;i++){
        i2c_adapter_list[i] = (struct lt_i2c_adapter_s *)0;
    }
    lt_exit_critical();
}

int i2c_adapter_register(struct lt_i2c_adapter_s *adpt,int port)
{
    int ret = -1;
    lt_enter_critical();
    if(i2c_adapter_list[port] == 0){
        adpt->lock = lt_mutex_create();
        ret = adpt->init(adpt);
        i2c_adapter_list[port] = adpt;
    }else{
        ret = -1;
    }
    lt_exit_critical();
    return ret;
}

int i2c_device_register(struct lt_i2c_dev_s *i2c_dev,char *name,uint16_t flags)
{
    if(i2c_dev == NULL){
      return -1;
    }
    i2c_dev->dev.type = LT_Device_Class_I2CDevice;
    
    return lt_dev_register(&(i2c_dev->dev),name,flags);
}

int i2c_transfer(struct lt_dev_s *dev,struct lt_i2c_msg_s *msg,int num)
{
    int i;
    int transferd = 0;
    struct lt_i2c_dev_s  *i2c_dev = (struct lt_i2c_dev_s *)dev;
    struct lt_i2c_adapter_s *adpt = NULL;
    
    if(i2c_dev == NULL){
      return -1;
    }
    
    if(dev->type != LT_Device_Class_I2CDevice){
      return -1;
    }
    
    if(i2c_dev->port < 0 || i2c_dev->port >= I2C_ADAPTER_NUM_MAX){
      return -1;
    }
    
    lt_enter_critical();
    adpt = i2c_adapter_list[i2c_dev->port];
    lt_exit_critical();
      
    if(adpt == NULL){
      return -1;
    }
    
    if(adpt->lock == NULL){
      return -1;
    }

    if(lt_mutex_take(adpt->lock,10) == LT_OK){
        if(adpt->owner != i2c_dev){
            adpt->owner = i2c_dev;
            if(adpt->configure != NULL){
                adpt->configure(adpt,&(i2c_dev->cfg));
            }
        }
        
        for(i = 0;i < num;i++){
            msg[i].addr = i2c_dev->address;
        }
        
        transferd = adpt->transfer(adpt,msg,num);
        
        lt_mutex_release(adpt->lock);
        return transferd;
    }
    return -1;
}

lt_status i2c_configure(struct lt_dev_s *dev,struct lt_i2c_cfg_s *cfg)
{
    struct lt_i2c_dev_s  *i2c_dev = (struct lt_i2c_dev_s *)dev;
    struct lt_i2c_adapter_s *adpt = NULL;
    if(i2c_dev == NULL){
        return LT_ERR;
    }
    if(i2c_dev->port < 0 || i2c_dev->port >= I2C_ADAPTER_NUM_MAX){
        return LT_ERR;
    }

    lt_enter_critical();
    adpt = i2c_adapter_list[i2c_dev->port];
    lt_exit_critical();

    if(lt_mutex_take(adpt->lock,10) == LT_OK){
        adpt->configure(adpt,&(i2c_dev->cfg));
        if(adpt->owner != i2c_dev){
            adpt->owner = i2c_dev;
        }
        lt_mutex_release(adpt->lock);
        return LT_OK;
    }
    return LT_ERR;
}


int lt_i2c_master_send(struct lt_dev_s *dev,uint8_t *buffer,int size)
{
	struct lt_i2c_msg_s msg;

	msg.buff   = buffer;
	msg.length = size;
	msg.flags  = LT_I2C_WR;

	int result = i2c_transfer(dev,&msg,1);
	return result > 0 ? size : result;
}

int lt_i2c_master_recv(struct lt_dev_s *dev,uint8_t *buffer,int size)
{
	struct lt_i2c_msg_s msg;

	msg.buff   = buffer;
	msg.length = size;
	msg.flags  = LT_I2C_RD;

	int result = i2c_transfer(dev,&msg,1);
	return result > 0 ? size : result;
}

int lt_i2c_read_from_addr(struct lt_dev_s *dev,uint8_t addr,uint8_t *buffer,int size)
{
	struct lt_i2c_msg_s msg[2];

	uint8_t reg = addr;
	
	msg[0].buff   = &reg;
	msg[0].length = 1;
	msg[0].flags  = LT_I2C_WR;

	msg[1].buff   = buffer;
	msg[1].length = size;
	msg[1].flags  = LT_I2C_RD | LT_I2C_REPEATED_START;

	if(i2c_transfer(dev,msg,2) > 0){
		return size;
	}
	return 0;
}

int lt_i2c_write_to_addr(struct lt_dev_s *dev,uint8_t addr,uint8_t *buffer,int size)
{
	struct  lt_i2c_msg_s msg;
	int     write_len = 0;
	uint8_t write_buffer[LT_I2C_MSG_LEN_MAX +1];
	int i;

	write_len = size > LT_I2C_MSG_LEN_MAX ? LT_I2C_MSG_LEN_MAX : size;

	write_buffer[0] = addr;
	for(i = 0;i < write_len;i++){
		write_buffer[i+1] = buffer[i];
	}
	
	msg.buff   = write_buffer;
	msg.length = write_len+1;
	msg.flags  = LT_I2C_WR;

	int result = i2c_transfer(dev,&msg,1);
	return result > 0 ? write_len : result;
}

int i2c_bus_scan(struct lt_dev_s *dev, uint8_t *found_devices, int max_devices)
{
    int count = 0;
    uint8_t dummy_data = 0;
    
    for(uint8_t addr = 1; addr < 127; addr++) {  // Skip address 0
        struct lt_i2c_msg_s msg;
        msg.addr = addr;
        msg.flags = LT_I2C_WR;
        msg.buff = &dummy_data;
        msg.length = 0;  // Just send address for ACK check
        
        // Temporarily change device address for scanning
        struct lt_i2c_dev_s *i2c_dev = (struct lt_i2c_dev_s *)dev;
        uint16_t original_addr = i2c_dev->address;
        i2c_dev->address = addr;
        
        int result = i2c_transfer(dev, &msg, 1);
        
        // Restore original address
        i2c_dev->address = original_addr;
        
        if(result >= 0) {  // ACK received
            if(found_devices && count < max_devices) {
                found_devices[count] = addr;
            }
            count++;
        }
    }
    
    return count;
}


