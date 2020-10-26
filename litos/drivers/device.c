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
#include "ipc.h"
#include "string.h"
#include "mm.h"
#if LT_USING_DEVICE == 1

#ifdef  __cplusplus
extern "C"
{
#endif
    
static struct lt_dev_s *device_address_list[LT_DEV_NUM_MAX] = {0};
static        mutex_t   device_address_list_mutex;

#ifdef LT_DEV_STANDALONE
int32_t dev_lock_init(struct lt_lock_s *lock)
{
	lock->id = 0;
	return 0;
}
int32_t  lt_dev_lock(struct lt_lock_s *lock,uint32_t time_out_ms)
{
	lock->id = 1;
	return 0;
}
void  lt_dev_unlock(struct lt_lock_s *lock)
{
	lock->id = 0;
	
}
#endif

#ifdef LT_DEV_LITOS

#endif

void lt_device_init(void){
	memset(device_address_list,NULL,sizeof(device_address_list));
	device_address_list_mutex = lt_mutex_create();
}

int32_t lt_dev_find(const char* name)
{
    int32_t i;
	int32_t ret = -1;
	
	if(lt_mutex_take(device_address_list_mutex,100000) == LT_OK){
        for(i = 0;i < LT_DEV_NUM_MAX;i++){
            if(device_address_list[i] != NULL){
                if(strcmp(name,device_address_list[i]->name) == 0){
                    ret = i;
                    break;
                }
            }
        }
        lt_mutex_release(device_address_list_mutex);
    }
	return ret;
}

int32_t lt_dev_register(struct lt_dev_s *dev,const char *name,uint16_t flags)
{
    int32_t i;
	int32_t ret = -1;
    int32_t name_length = 0;
	
	if(lt_dev_find(name) >= 0){
		return -1;
	}
	
	if(lt_mutex_take(device_address_list_mutex,100000) == LT_OK){
        for(i = 0;i < LT_DEV_NUM_MAX;i++){
            if(device_address_list[i] == NULL){
                dev->flag = flags;
                dev->mutex = lt_mutex_create();
                device_address_list[i] = dev;
                name_length = strlen(name);
                name_length = name_length > LT_MAX_OBJ_NAME_LEN ?  LT_MAX_OBJ_NAME_LEN : name_length;
                strncpy(device_address_list[i]->name,name,name_length);
                ret = 0;
                break;
            }
        }
       
        lt_mutex_release(device_address_list_mutex);
    }
	return ret;
}
int32_t lt_dev_unregister(struct lt_dev_s *dev)
{
	int32_t i;
	int32_t ret = -1;
	
	if(lt_mutex_take(device_address_list_mutex,100000) == LT_OK){
        for(i = 0;i < LT_DEV_NUM_MAX;i++){
            if(device_address_list[i] != NULL){
                if(device_address_list[i] == dev){
                    device_address_list[i] = NULL;
                    ret = 0;
                    break;
                }
            }
        }
        lt_mutex_release(device_address_list_mutex);
    }
	return ret;
}


int32_t lt_dev_open(char *name,uint16_t oflag)
{
	struct lt_dev_s *dev = NULL;
	int32_t ret = 0;
	int32_t fd = -1;
	
	fd = lt_dev_find(name);
    
    if(fd < 0){
        return -1;
    }
    
    if(lt_mutex_take(device_address_list_mutex,100000) == LT_OK){
        dev = device_address_list[fd];
        lt_mutex_release(device_address_list_mutex);
    }
    
    if(lt_mutex_take(dev->mutex,100000) == LT_OK){
        if(!(dev->flag & LT_DEVICE_FLAG_ACTIVATED)){
            if(dev->init != NULL){
                ret = dev->init(dev);
                if(ret != 0){
                    fd = ret;
                    goto _out;
                }else{
                    dev->flag |= LT_DEVICE_FLAG_ACTIVATED;
                }
            }else{
                fd = -1;
                goto _out;
            }
        }
   
	
        if((dev->flag & LT_DEVICE_FLAG_STANDALONE)){
            if(dev->ref_count > 0){
                fd = -2;
                goto _out;
            }
        }
        
        if(dev->open != NULL){
            ret = dev->open(dev,oflag);
            if(ret == 0){
                dev->ref_count++;
                dev->open_flag |= oflag;
            }else{
                fd = -1;
            }
        }else{
            fd = -1;
        }
        lt_mutex_release(dev->mutex);
    }else{
        ret = LT_ERR_TIMEOUT;
    }
    
_out:
    return fd;
}

int32_t lt_dev_close(int32_t fd)
{
	int32_t ret = 0;
	struct lt_dev_s *dev = NULL;
	
	if(fd >= LT_MAX_OBJ_NAME_LEN){
		return -1;
	}
	lt_mutex_take(device_address_list_mutex,100000);
	dev = device_address_list[fd];
    lt_mutex_release(device_address_list_mutex);
    
    if(dev == NULL ){
        return -1;
    } 
	
    if(lt_mutex_take(dev->mutex,100000) == LT_OK){
        if(dev->close != NULL){
            if(dev->ref_count > 0){
                dev->ref_count--;
                if(dev->ref_count == 0){
                    ret = dev->close(dev);
                    dev->open_flag = 0x00;
                }else{
                    ret = 0;
                }
            }
        }
        lt_mutex_release(dev->mutex);
    }else{
        ret = LT_ERR_TIMEOUT;
    }

	return ret;
}

int32_t lt_dev_read(int32_t fd, void *buffer, int32_t size,int32_t pos)
{
    int ret;
	struct lt_dev_s *dev = NULL;
	
	if(fd >= LT_DEV_NUM_MAX || fd < 0){
		return -1;
	}
	lt_mutex_take(device_address_list_mutex,100000);
	dev = device_address_list[fd];
	lt_mutex_release(device_address_list_mutex);
	if(dev == NULL){
		return -1;
	}
    
    if(lt_mutex_take(dev->mutex,100000) == LT_OK){
        if(dev->ref_count > 0){
            if(dev->read != NULL){
                ret = dev->read(dev,buffer,size,pos);
            }			
        }else{
            ret = -1;
        }
        lt_mutex_release(dev->mutex);
    }else{
        ret = LT_ERR_TIMEOUT;
    }
	return ret;
}

int32_t lt_dev_write(int32_t fd, const void *buffer, int32_t size,int32_t pos)
{
    int ret;
	struct lt_dev_s *dev = NULL;
	
	if(fd >= LT_DEV_NUM_MAX || fd < 0){
		return -1;
	}
	lt_mutex_take(device_address_list_mutex,100000);
	dev = device_address_list[fd];
	lt_mutex_release(device_address_list_mutex);
    
	if(dev == NULL){
		return -1;
	}
	
    if(lt_mutex_take(dev->mutex,100000) == LT_OK){
        if(dev->ref_count > 0){
            if(dev->write != NULL){
                ret = dev->write(dev,buffer,size,pos);
            }			
        }else{
            ret = -1;
        }
        lt_mutex_release(dev->mutex);
    }else{
        ret = LT_ERR_TIMEOUT;
    }
	return ret;
}

int32_t lt_dev_ioctl(int32_t fd, uint8_t cmd, void *args)
{
    int ret;
	struct lt_dev_s *dev = NULL;
	
	if(fd >= LT_DEV_NUM_MAX || fd < 0){
		return -1;
	}
	lt_mutex_take(device_address_list_mutex,100000);
	dev = device_address_list[fd];
	lt_mutex_release(device_address_list_mutex);
    
	if(dev == NULL){
		return -1;
	}
	
    if(lt_mutex_take(dev->mutex,100000) == LT_OK){
        if(dev->ref_count > 0){
            if(dev->ioctl != NULL){
                ret = dev->ioctl(dev,cmd,args);
            }			
        }else{
            ret = -1;
        }
        lt_mutex_release(dev->mutex);
    }else{
        ret = LT_ERR_TIMEOUT;
    }
	return ret;
}


#ifdef  __cplusplus
}
#endif

#endif
