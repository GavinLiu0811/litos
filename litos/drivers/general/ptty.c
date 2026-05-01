#include "ptty.h"


static int32_t ptty_init(struct lt_dev_s *dev)
{
    int32_t result = -1;
    struct ptty_device_s *ptty = (struct ptty_device_s *)dev;

    if(ptty->inited == false){
        ptty->mutex = lt_mutex_create();

        if(lt_mutex_take(ptty->mutex,PTTY_IO_TIMEOUT) == LT_OK){
            (void)ring_buffer_init(&(ptty->buf), ptty->mem, PTTY_BUFFER_SIZE);
            lt_mutex_release(ptty->mutex);
            ptty->inited = true;
            result = 0;
        }
    }else{
        result = 0;
    }

    if(result == 0){
        if(ptty->far != NULL){
            if(ptty->far->inited == true){
                if(lt_mutex_take(ptty->far->mutex,PTTY_IO_TIMEOUT) == LT_OK){
                    (void)ring_buffer_clear(&(ptty->far->buf));
                    lt_mutex_release(ptty->far->mutex);
                }
            }
        }
    }

    return result;
}

static int32_t ptty_open(struct lt_dev_s *dev, uint16_t oflag)
{
    (void)dev;
    (void)oflag;

    return 0;
}

static int32_t  ptty_write(struct lt_dev_s *dev, const void *buffer, int32_t size,int32_t pos)
{
    int ret;
    struct ptty_device_s *ptty = (struct ptty_device_s *)dev;

    (void)pos;

    if(ptty->inited == true){
        if(lt_mutex_take(ptty->mutex,PTTY_IO_TIMEOUT) == LT_OK){
            ret = (int)ring_buffer_put(&(ptty->buf), buffer, size);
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

static int32_t ptty_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos)
{
    int ret;
    struct ptty_device_s *ptty = (struct ptty_device_s *)dev;

    (void)pos;

    if(ptty->far != NULL){
        if(ptty->far->inited == true){
            if(lt_mutex_take(ptty->far->mutex,PTTY_IO_TIMEOUT) == LT_OK){
                ret = (int)ring_buffer_get(&(ptty->far->buf), buffer, size);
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

    (void)lt_dev_register(dev, former_name, O_RDWR);

    dev = (struct lt_dev_s *)latter;

    dev->init  = ptty_init;
    dev->open  = ptty_open;
    dev->read  = ptty_read;
    dev->write = ptty_write;

    latter->far = former;
    latter->inited = false;

    (void)lt_dev_register(dev, latter_name, O_RDWR);
    
    return 0;
}





