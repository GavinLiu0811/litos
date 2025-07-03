#include "ptty.h"


int32_t ptty_init(struct lt_dev_s *dev)
{
    struct ptty_device_s *ptty = (struct ptty_device_s *)dev;

    if(ptty->inited == false){
        ptty->mutex = lt_mutex_create();

        if(lt_mutex_take(ptty->mutex,PTTY_IO_TIMEOUT) == LT_OK){
            ring_buffer_init(&(ptty->buf), ptty->mem, PTTY_BUFFER_SIZE);
            lt_mutex_release(ptty->mutex);
            ptty->inited = true;
        }else{
            return -1;
        }
    }

    if(ptty->far != NULL){
        if(ptty->far->inited == true){
            if(lt_mutex_take(ptty->far->mutex,PTTY_IO_TIMEOUT) == LT_OK){
                ring_buffer_clear(&(ptty->far->buf));
                lt_mutex_release(ptty->far->mutex);
            }
        }
    }

    return 0;
}

int32_t ptty_open(struct lt_dev_s *dev, uint16_t oflag)
{

    return 0;
}

int32_t  ptty_write(struct lt_dev_s *dev, const void *buffer, int32_t size,int32_t pos)
{
    int ret;
    struct ptty_device_s *ptty = (struct ptty_device_s *)dev;

    if(ptty->inited == true){
        if(lt_mutex_take(ptty->mutex,PTTY_IO_TIMEOUT) == LT_OK){
            ret = ring_buffer_put(&(ptty->buf), buffer, size);
            lt_mutex_release(ptty->mutex);
            ptty->inited = true;
        }else{
            ret = -1;
        }
    }else{
        ret = 0;
    }

    return ret;
}

int32_t ptty_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos)
{
    int ret;
    struct ptty_device_s *ptty = (struct ptty_device_s *)dev;

    if(ptty->far != NULL){
        if(ptty->far->inited == true){
            if(lt_mutex_take(ptty->far->mutex,PTTY_IO_TIMEOUT) == LT_OK){
                ret = ring_buffer_get(&(ptty->far->buf), buffer, size);
                lt_mutex_release(ptty->far->mutex);
            }else{
                ret = -1;
            }
        }else{
            ret = 0;
        }
    }else{
        ret = -2;
    }
	return ret;
}

int ptty_register(struct ptty_device_s *former, char* former_name, struct ptty_device_s *latter, char* latter_name)
{
    struct lt_dev_s *dev = (struct lt_dev_s *)former;

    dev->init  = ptty_init;
    dev->open  = ptty_open;
    dev->read  = ptty_read;
    dev->write = ptty_write;

    former->far = latter;
    former->inited = false;

    lt_dev_register(dev, former_name, O_RDWR);

    dev = (struct lt_dev_s *)latter;

    dev->init  = ptty_init;
    dev->open  = ptty_open;
    dev->read  = ptty_read;
    dev->write = ptty_write;

    latter->far = former;
    latter->inited = false;

    lt_dev_register(dev, latter_name, O_RDWR);
    
    return 0;
}





