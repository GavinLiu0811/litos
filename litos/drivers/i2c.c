#include "i2c.h"
#include "ipc.h"

static struct lt_i2c_adapter_s *i2c_adapter_list[I2C_ADAPTER_NUM_MAX];

i2c_lock_t i2c_lock_create(void)
{
	return (i2c_lock_t)lt_mutex_create();
}
lt_status i2c_lock(i2c_lock_t lock,uint32_t milisec)
{
	return lt_mutex_take(lock,milisec);
}
lt_status i2c_unlock(i2c_lock_t lock)
{
	return lt_mutex_release(lock);
}

void i2c_init(void)
{
	int i;
	lt_interrupt_disable();
	for(i = 0;i < I2C_ADAPTER_NUM_MAX;i++){
		i2c_adapter_list[i] = (struct lt_i2c_adapter_s *)0;
	}
	lt_interrupt_enable();
}

int i2c_adapter_register(struct lt_i2c_adapter_s *adpt,int port)
{
	int ret = -1;
	lt_interrupt_disable();
	if(i2c_adapter_list[port] == 0){
		adpt->lock = i2c_lock_create();
        ret = adpt->init(adpt);
        i2c_adapter_list[port] = adpt;
	}else{
		ret = -1;
	}
	lt_interrupt_enable();
	return ret;
}

int i2c_device_register(struct lt_i2c_dev_s *i2c_dev,char *name,uint16_t flags)
{
	if(i2c_dev == NULL){
		return -1;
	}
	return lt_dev_register(&(i2c_dev->dev),name,flags);
}

int i2c_transfer(struct lt_dev_s *dev,struct lt_i2c_msg_s *msg)
{
	int transferd = 0;
	struct lt_i2c_dev_s  *i2c_dev = (struct lt_i2c_dev_s *)dev;
	struct lt_i2c_adapter_s *adpt;
	if(i2c_dev == NULL){
		return -1;
	}
	if(i2c_dev->port < -1 && i2c_dev->port > I2C_ADAPTER_NUM_MAX){
		return -1;
	}
	lt_interrupt_disable();
	adpt = i2c_adapter_list[i2c_dev->port];
	lt_interrupt_enable();
	if(adpt == NULL){
		return -1;
	}
	if(adpt->lock == NULL){
		return -1;
	}
	
	if(i2c_lock(adpt->lock,10) == LT_OK){
        if(adpt->owner != i2c_dev){
            adpt->owner = i2c_dev;
            adpt->configure(adpt,&(i2c_dev->cfg));
        }
        
        transferd = adpt->transfer(adpt,msg);
        
        i2c_unlock(adpt->lock);
        return transferd;
    }
    return -1;
	
}

lt_status i2c_configure(struct lt_dev_s *dev,struct lt_i2c_cfg_s *cfg)
{
	struct lt_i2c_dev_s  *i2c_dev = (struct lt_i2c_dev_s *)dev;
	struct lt_i2c_adapter_s *adpt;
	if(i2c_dev == NULL){
		return LT_ERROR;
	}
	if(i2c_dev->port < -1 && i2c_dev->port > I2C_ADAPTER_NUM_MAX){
		return LT_ERROR;
	}
	lt_interrupt_disable();
	adpt = i2c_adapter_list[i2c_dev->port];
	lt_interrupt_enable();
	if(i2c_lock(adpt->lock,10) == LT_OK){
        adpt->configure(adpt,&(i2c_dev->cfg));
        if(adpt->owner != i2c_dev){
            adpt->owner = i2c_dev;
        }
        i2c_unlock(adpt->lock);
        return LT_OK;
    }
    return LT_ERROR;
}
