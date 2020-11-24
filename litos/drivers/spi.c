#include "spi.h"

static struct lt_spi_adapter_s *spi_adapter_list[SPI_ADAPTER_NUM_MAX];
static dev_lock_t spi_adapter_list_lock;

int spi_init(void)
{
	int i;
	spi_adapter_list_lock = dev_lock_create();
    
    if(dev_lock(spi_adapter_list_lock,1000000) == LT_OK){
        for(i = 0;i < SPI_ADAPTER_NUM_MAX;i++){
            spi_adapter_list[i] = (struct lt_spi_adapter_s *)0;
        }
        dev_unlock(spi_adapter_list_lock);
    }
	
	spi_adapter_list_lock = dev_lock_create();
	if(spi_adapter_list_lock == NULL){
		return -1;
	}
	return 0;
}

int spi_adapter_register(struct lt_spi_adapter_s *adpt,int port)
{
	int ret = -1;

	if(dev_lock(spi_adapter_list_lock,5000) == LT_OK){
		if(spi_adapter_list[port] == 0){
			adpt->lock = dev_lock_create();
			ret = adpt->init(adpt);
			spi_adapter_list[port] = adpt;
		}else{
			ret = -1;
		}
        dev_unlock(spi_adapter_list_lock);
	}else{
		ret = -1;
	}

	return ret;
}

int spi_device_register(struct lt_spi_dev_s *spi_dev,char *name,uint16_t flags)
{
	if(spi_dev == NULL){
		return -1;
	}
  spi_dev->dev.type = LT_Device_Class_SPIDevice;
	return lt_dev_register(&(spi_dev->dev),name,flags);
}

void spi_adapter_attach_cs(struct lt_spi_adapter_s *adpt, cs_init_t init, cs_handle_t take, cs_handle_t release)
{
    adpt->cs_init = init;
    adpt->cs_take = take;
    adpt->cs_release = release;
    
    if(adpt->cs_init != NULL){
        adpt->cs_init();
    }
}

int spi_transfer(struct lt_dev_s *dev,struct lt_spi_msg_s *msg)
{
	int transferd = 0;
	struct lt_spi_dev_s  *spi_dev = (struct lt_spi_dev_s *)dev;
	struct lt_spi_adapter_s *adpt = NULL;
	
    if(spi_dev == NULL){
        return -1;
    }

    if(dev->type != LT_Device_Class_SPIDevice){
     return -1;
    }
  
	if(spi_dev->port < -1 && spi_dev->port > SPI_ADAPTER_NUM_MAX){
		return -1;
	}
	if(dev_lock(spi_adapter_list_lock,1000000) == LT_OK){
        adpt = spi_adapter_list[spi_dev->port];
        dev_unlock(spi_adapter_list_lock);
    }
	if(adpt == NULL){
		return -1;
	}
	if(adpt->lock == NULL){
		return -1;
	}
	
	if(dev_lock(adpt->lock,10) == LT_OK){
		if(adpt->owner != spi_dev){
			adpt->owner = spi_dev;
			adpt->configure(adpt,&(spi_dev->cfg));
		}
		
		if(msg->cs_take == 1){
            if(adpt->cs_take != NULL){
                adpt->cs_take(spi_dev->cs_id);
            }
        }
		transferd = adpt->transfer(adpt,msg);
		if(msg->cs_release == 1){
            if(adpt->cs_release != NULL){
                adpt->cs_release(spi_dev->cs_id);
            }
        }
		
		dev_unlock(adpt->lock);
		return transferd;
	}else{
		return -1;
	}
	
}

lt_status spi_configure(struct lt_dev_s *dev,struct lt_spi_cfg_s *cfg)
{
	struct lt_spi_dev_s  *spi_dev = (struct lt_spi_dev_s *)dev;
	struct lt_spi_adapter_s *adpt = NULL;
	if(spi_dev == NULL){
		return LT_ERR;
	}
	if(spi_dev->port < -1 && spi_dev->port > SPI_ADAPTER_NUM_MAX){
		return LT_ERR;
	}
    
	if(dev_lock(spi_adapter_list_lock,1000000) == LT_OK){
        adpt = spi_adapter_list[spi_dev->port];
        dev_unlock(spi_adapter_list_lock);
    }
    
	if(dev_lock(adpt->lock,10) == LT_OK){
		adpt->configure(adpt,&(spi_dev->cfg));
		if(adpt->owner != spi_dev){
			adpt->owner = spi_dev;
		}
		dev_unlock(adpt->lock);
		return LT_OK;
	}
	return LT_ERR;
}

int spi_write_then_read(struct lt_dev_s *dev,
		void *txbuf, unsigned n_tx,
		void *rxbuf, unsigned n_rx)
{
	struct lt_spi_msg_s msg;
	msg.cs_take      = 1;
	msg.cs_release   = 0;
	msg.send_buffer  = (unsigned char *)txbuf;
	msg.recv_buffer  = NULL; 
	msg.length       = n_tx;
	
	spi_transfer(dev,&msg);
	
	msg.cs_take      = 0;
	msg.cs_release   = 1;
	msg.send_buffer  = NULL;
	msg.recv_buffer  = (unsigned char *)rxbuf;
	msg.length       = n_rx;
	
	return spi_transfer(dev,&msg);
}

int spi_write_then_write(struct lt_dev_s *dev,
		void *txbuf1, unsigned n_tx1,
		void *txbuf2, unsigned n_tx2)
{
	struct lt_spi_msg_s msg;
	msg.cs_take      = 1;
	msg.cs_release   = 0;
	msg.send_buffer  = (unsigned char *)txbuf1;
	msg.recv_buffer  = NULL; 
	msg.length       = n_tx1;
	
	spi_transfer(dev,&msg);
	
	msg.cs_take      = 0;
	msg.cs_release   = 1;
	msg.send_buffer  = (unsigned char *)txbuf2;
	msg.recv_buffer  = NULL; 
	msg.length       = n_tx2;
	
	return spi_transfer(dev,&msg);
}

int spi_write(struct lt_dev_s *dev,void *buf, unsigned n_tx)
{
	struct lt_spi_msg_s msg;
	msg.cs_take      = 1;
	msg.cs_release   = 1;
	msg.send_buffer  = (unsigned char *)buf;
	msg.recv_buffer  = NULL; 
	msg.length       = n_tx;
	
	return spi_transfer(dev,&msg);
}

int spi_read(struct lt_dev_s *dev,void *buf, unsigned n_rx)
{
	struct lt_spi_msg_s msg;
	msg.cs_take      = 1;
	msg.cs_release   = 1;
	msg.send_buffer  = NULL;
	msg.recv_buffer  = (unsigned char *)buf;
	msg.length       = n_rx;
	
	return spi_transfer(dev,&msg);
}


