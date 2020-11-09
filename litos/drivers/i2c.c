#include "i2c.h"

static struct lt_i2c_adapter_s *i2c_adapter_list[I2C_ADAPTER_NUM_MAX];
static dev_lock_t  i2c_adapter_list_lock;


void i2c_init(void)
{
    int i;
    i2c_adapter_list_lock = dev_lock_create();

    if(dev_lock(i2c_adapter_list_lock,1000000) == LT_OK){
        for(i = 0;i < I2C_ADAPTER_NUM_MAX;i++){
            i2c_adapter_list[i] = (struct lt_i2c_adapter_s *)0;
        }
        dev_unlock(i2c_adapter_list_lock);
    }
}

int i2c_adapter_register(struct lt_i2c_adapter_s *adpt,int port)
{
    int ret = -1;
    if(dev_lock(i2c_adapter_list_lock,1000000) == LT_OK){
        if(i2c_adapter_list[port] == 0){
            adpt->lock = dev_lock_create();
            ret = adpt->init(adpt);
            i2c_adapter_list[port] = adpt;
        }else{
            ret = -1;
        }
        dev_unlock(i2c_adapter_list_lock);
    }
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
    
    if(i2c_dev->port < -1 && i2c_dev->port > I2C_ADAPTER_NUM_MAX){
      return -1;
    }
    
    if(dev_lock(i2c_adapter_list_lock,1000000) == LT_OK){
        adpt = i2c_adapter_list[i2c_dev->port];
        dev_unlock(i2c_adapter_list_lock);
    }
      
    if(adpt == NULL){
      return -1;
    }
    
    if(adpt->lock == NULL){
      return -1;
    }

    if(dev_lock(adpt->lock,10) == LT_OK){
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
        
        dev_unlock(adpt->lock);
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
    if(i2c_dev->port < -1 && i2c_dev->port > I2C_ADAPTER_NUM_MAX){
        return LT_ERR;
    }
    if(dev_lock(i2c_adapter_list_lock,1000000) == LT_OK){
        adpt = i2c_adapter_list[i2c_dev->port];
        dev_unlock(i2c_adapter_list_lock);
    }
    if(dev_lock(adpt->lock,10) == LT_OK){
        adpt->configure(adpt,&(i2c_dev->cfg));
        if(adpt->owner != i2c_dev){
            adpt->owner = i2c_dev;
        }
        dev_unlock(adpt->lock);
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

	return i2c_transfer(dev,&msg,1) * size;
	
}

int lt_i2c_master_recv(struct lt_dev_s *dev,uint8_t *buffer,int size)
{
	struct lt_i2c_msg_s msg;

	msg.buff   = buffer;
	msg.length = size;
	msg.flags  = LT_I2C_RD;

	return i2c_transfer(dev,&msg,1) * size;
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
	msg[1].flags  = LT_I2C_RD;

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

	return i2c_transfer(dev,&msg,1) * size;
}


