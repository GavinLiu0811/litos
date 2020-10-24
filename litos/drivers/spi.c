#include "spi.h"
#include "ipc.h"

static struct lt_spi_adapter_s *spi_adapter_list[SPI_ADAPTER_NUM_MAX];
static spi_lock_t spi_adapter_list_lock;
spi_lock_t spi_lock_create(void)
{
	return (spi_lock_t)lt_mutex_create();
}
lt_status spi_lock(spi_lock_t lock,uint32_t milisec)
{
	return lt_mutex_take(lock,milisec);
}
lt_status spi_unlock(spi_lock_t lock)
{
	return lt_mutex_release(lock);
}

int spi_init(void)
{
	int i;
	lt_interrupt_disable();
	for(i = 0;i < SPI_ADAPTER_NUM_MAX;i++){
		spi_adapter_list[i] = (struct lt_spi_adapter_s *)0;
	}
	lt_interrupt_enable();
	spi_adapter_list_lock = spi_lock_create();
	if(spi_adapter_list_lock == NULL){
		return -1;
	}
	return 0;
}

int spi_adapter_register(struct lt_spi_adapter_s *adpt,int port)
{
	int ret = -1;

	if(spi_lock(spi_adapter_list_lock,5000) == LT_OK){
		if(spi_adapter_list[port] == 0){
			adpt->lock = spi_lock_create();
			ret = adpt->init(adpt);
			spi_adapter_list[port] = adpt;
		}else{
			ret = -1;
		}
	}else{
		ret = -1;
	}
	spi_unlock(spi_adapter_list_lock);

	return ret;
}

int spi_device_register(struct lt_spi_dev_s *spi_dev,char *name,uint16_t flags)
{
	if(spi_dev == NULL){
		return -1;
	}
	return lt_dev_register(&(spi_dev->dev),name,flags);
}

int spi_transfer(struct lt_dev_s *dev,struct lt_spi_msg_s *msg)
{
	int transferd = 0;
	struct lt_spi_dev_s  *spi_dev = (struct lt_spi_dev_s *)dev;
	struct lt_spi_adapter_s *adpt;
	if(spi_dev == NULL){
		return -1;
	}
	if(spi_dev->port < -1 && spi_dev->port > SPI_ADAPTER_NUM_MAX){
		return -1;
	}
	lt_interrupt_disable();
	adpt = spi_adapter_list[spi_dev->port];
	lt_interrupt_enable();
	if(adpt == NULL){
		return -1;
	}
	if(adpt->lock == NULL){
		return -1;
	}
	
	if(spi_lock(adpt->lock,10) == LT_OK){
		if(adpt->owner != spi_dev){
			adpt->owner = spi_dev;
			adpt->configure(adpt,&(spi_dev->cfg));
		}
		
		if(msg->cs_take == 1){
			spi_dev->cs_take();
		}
		transferd = adpt->transfer(adpt,msg);
		if(msg->cs_release == 1){
			spi_dev->cs_release();
		}
		
		spi_unlock(adpt->lock);
		return transferd;
	}else{
		return -1;
	}
	
}

lt_status spi_configure(struct lt_dev_s *dev,struct lt_spi_cfg_s *cfg)
{
	struct lt_spi_dev_s  *spi_dev = (struct lt_spi_dev_s *)dev;
	struct lt_spi_adapter_s *adpt;
	if(spi_dev == NULL){
		return LT_ERROR;
	}
	if(spi_dev->port < -1 && spi_dev->port > SPI_ADAPTER_NUM_MAX){
		return LT_ERROR;
	}
	lt_interrupt_disable();
	adpt = spi_adapter_list[spi_dev->port];
	lt_interrupt_enable();
	if(spi_lock(adpt->lock,10) == LT_OK){
		adpt->configure(adpt,&(spi_dev->cfg));
		if(adpt->owner != spi_dev){
			adpt->owner = spi_dev;
		}
		spi_unlock(adpt->lock);
		return LT_OK;
	}
	return LT_ERROR;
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
