/*
 * @file          device.c
 * @author        Gavin Liu
 * @version       v0.1
 * @brief         a implementation of device management,it is easy to port rtos environment.    
 *                
 * Change Logs:
 * Date           Author       Notes
 * 2016-05-22     Gavin Liu    release 
 */
 
 


#include "device.h"
#include "litos_port.h"
#include "string.h"
#include "mm.h"
#if LT_USING_DEVICE == 1

#ifdef  __cplusplus
extern "C"
{
#endif
struct lt_device_node dev_list = {NULL,NULL};

static struct lt_dev_s *device_address_list[LT_MAX_DEVICE_OPEN_NUM] = {0};

void lt_device_init(void){
	memset(device_address_list,NULL,sizeof(device_address_list));
}

static struct lt_dev_s *lt_dev_find(const char* name)
{
	struct lt_device_node *dev_ptr = &dev_list;
	struct lt_dev_s *ret = NULL;
	
	lt_interrupt_disable();
	if(dev_ptr->device == NULL){
		ret = NULL;
	}else{
		do{
			if(strcmp(dev_ptr->name,name) == 0){
				ret = dev_ptr->device;
				break;
			}else{
				dev_ptr = dev_ptr->next;
			}
		}while(dev_ptr != NULL);
	}
	lt_interrupt_enable();
	return ret;
}

int lt_dev_register(struct lt_dev_s *dev,const char *name,uint16_t flags)
{
	struct lt_device_node *dev_ptr = &dev_list;
	int ret = LT_OK;
	
	if(lt_dev_find(name) != NULL){
		return -LT_ERROR;
	}
	dev->flag = flags;
	lt_interrupt_disable();
	if(dev_ptr->device == NULL){
		dev_ptr->device = dev;
		strcpy(dev_ptr->name,name);
		dev_ptr->next = NULL;
	}else{
		while(dev_ptr != NULL){
			if(dev_ptr->next == NULL){
				dev_ptr->next = lt_malloc(sizeof(struct lt_device_node));
				if(dev_ptr->next != NULL){
					dev_ptr->next->device = dev;
					strcpy(dev_ptr->next->name,name);
					dev_ptr->next->next = NULL;
					ret =  LT_OK;
					break;
				}else{
					ret =  -LT_ERROR;
					break;
				}
				
			}else{
				dev_ptr = dev_ptr->next;
			}
		}
	}
	lt_interrupt_enable();
	return ret;
}
int lt_dev_unregister(struct lt_dev_s *dev)
{
	return 0;
}


int lt_dev_open(char *name,uint16_t oflag)
{
	struct lt_dev_s *dev = NULL;
	int ret = 0;
	int i = 0;
	int fd = -1;
	int null_num = -1;
	
	dev = lt_dev_find(name);
	if(dev == NULL){
		return -LT_ERROR;
	}else{
		if(!(dev->flag & DEVICE_FLAG_ACTIVATED)){
			if(dev->init != NULL){
				ret = dev->init(dev);
				if(ret != LT_OK){
					return -LT_ERROR;;
				}else{
					dev->flag |= DEVICE_FLAG_ACTIVATED;
				}
			}else{
				return -LT_ERROR;;
			}
			
		}
		if((dev->flag & DEVICE_FLAG_STANDALONE)){
			if(dev->ref_count > 0){
				return -LT_EBUSY;
			}
		}
		
		if(dev->open != NULL){
			ret = dev->open(dev,oflag);
			if(ret == LT_OK){
			    lt_interrupt_disable();
				dev->ref_count++;
				dev->flag |= oflag;
	
				for(i = 0;i < LT_MAX_DEVICE_OPEN_NUM;i++){
					if(device_address_list[i] == dev){
						fd = i;
						break;
					}
					if(device_address_list[i] == NULL){
						if(null_num < 0)
							null_num = i;
					}
				}
				if(fd < 0){
					fd = null_num;
					device_address_list[fd] = dev;
					dev->open_flag = oflag;
				}
				lt_interrupt_enable();
			}else{
				fd = -LT_ERROR;
			}
		}else{
			fd = -LT_ERROR;
		}
		return fd;
	}
}
int lt_dev_close(int fd)
{
	int ret = 0;
	struct lt_dev_s *dev = NULL;
	
	if(fd >= LT_MAX_DEVICE_OPEN_NUM){
		return -LT_ERROR;
	}
	lt_interrupt_disable();
	dev = (struct lt_dev_s*)device_address_list[fd];
	lt_interrupt_enable();
	
	if(dev == NULL || dev->close == NULL){
		return -LT_ERROR;
	}  
	if(dev->ref_count > 0){
		dev->ref_count--;
		if(dev->ref_count == 0){
			ret = dev->close(dev);
			lt_interrupt_disable();
			device_address_list[fd] = NULL;
			dev->open_flag = 0x00;
			lt_interrupt_enable();
		}
	}else{
		return -LT_ERROR;
	}
	return ret;
}

int lt_dev_read(int fd, void *buffer, int size,int pos)
{
	struct lt_dev_s *dev = NULL;
	
	if(fd >= LT_MAX_DEVICE_OPEN_NUM){
		return -LT_ERROR;
	}
	lt_interrupt_disable();
	dev = (struct lt_dev_s*)device_address_list[fd];
	lt_interrupt_enable();
	if(dev == NULL){
		return -LT_ERROR;
	}
	
	if(dev->ref_count > 0){
		if(dev->read != NULL){
			return dev->read(dev,buffer,size,pos);
		}			
	}else{
		return -LT_ERROR;
	}
	return -LT_ERROR;
}

int lt_dev_write(int fd, const void *buffer, int size,int pos)
{
	struct lt_dev_s *dev = NULL;
	
	if(fd >= LT_MAX_DEVICE_OPEN_NUM){
		return -LT_ERROR;
	}
	lt_interrupt_disable();
	dev = (struct lt_dev_s*)device_address_list[fd];
	lt_interrupt_enable();
	if(dev == NULL){
		return -LT_ERROR;
	}
	
	if(dev->ref_count > 0){
		if(dev->write != NULL){
			return dev->write(dev,buffer,size,pos);
		}			
	}else{
		return -LT_ERROR;
	}
	return -LT_ERROR;
}

int lt_dev_ioctl(int fd, uint8_t cmd, void *args)
{
	struct lt_dev_s *dev = NULL;
	
	if(fd >= LT_MAX_DEVICE_OPEN_NUM){
		return -LT_ERROR;
	}
	lt_interrupt_disable();
	dev = (struct lt_dev_s*)device_address_list[fd];
	lt_interrupt_enable();
	if(dev == NULL){
		return -LT_ERROR;
	}
	
	if(dev->ref_count > 0){
		if(dev->ioctl != NULL){
			return dev->ioctl(dev,cmd,args);
		}			
	}else{
		return -LT_ERROR;
	}
	return -LT_ERROR;
}

#ifdef  __cplusplus
}
#endif

#endif
