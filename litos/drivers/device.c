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
#include "string.h"

static struct lt_dev_s* device_address_list[LT_DEV_NUM_MAX] = { 0 };

// cppcheck-suppress misra-c2012-8.7
void lt_dev_init(void)
{
    lt_enter_critical();
    (void)memset(device_address_list, 0x00, sizeof(device_address_list));
    lt_exit_critical();
}

// cppcheck-suppress misra-c2012-8.7
struct lt_dev_s* lt_dev_get_by_name(const char* name)
{
    int32_t i;
    struct lt_dev_s* dev = NULL;

    lt_enter_critical();
    for (i = 0; i < LT_DEV_NUM_MAX; i++) {
        if (device_address_list[i] != NULL) {
            if (strcmp(name, device_address_list[i]->name) == 0) {
                dev = device_address_list[i];
                break;
            }
        }
    }
    lt_exit_critical();
    return dev;
}

// cppcheck-suppress misra-c2012-8.7
int32_t lt_dev_register(struct lt_dev_s* dev, const char* name, uint16_t flags)
{
    int32_t i;
    int32_t ret = -1;
    int32_t name_length = 0;

    if (lt_dev_get_by_name(name) != NULL) {
        ret = -1;
    } else {
        lt_enter_critical();
        for (i = 0; i < LT_DEV_NUM_MAX; i++) {
            if (device_address_list[i] == NULL) {
                dev->flag = flags;
                device_address_list[i] = dev;
                name_length = (int32_t)strlen(name);
                name_length = (name_length > (int32_t)LT_MAX_OBJ_NAME_LEN) ? (int32_t)LT_MAX_OBJ_NAME_LEN : name_length;
                (void)strncpy(device_address_list[i]->name, name, (size_t)name_length);
                ret = 0;
                break;
            }
        }
        lt_exit_critical();
    }
    return ret;
}

// cppcheck-suppress misra-c2012-8.7
int32_t lt_dev_unregister(struct lt_dev_s* dev)
{
    int32_t i;
    int32_t ret = -1;

    lt_enter_critical();
    for (i = 0; i < LT_DEV_NUM_MAX; i++) {
        if (device_address_list[i] != NULL) {
            if (device_address_list[i] == dev) {
                device_address_list[i] = NULL;
                ret = 0;
                break;
            }
        }
    }
    lt_exit_critical();
    return ret;
}

// cppcheck-suppress misra-c2012-8.7
int32_t lt_dev_open(struct lt_dev_s* dev, uint16_t oflag)
{
    int32_t ret = -1;

    if (dev != NULL) {
        if ((dev->flag & LT_DEVICE_FLAG_ACTIVATED) == 0u) {
            if (dev->init != NULL) {
                ret = dev->init(dev);
                if (ret == 0) {
                    dev->flag = (uint16_t)(dev->flag | LT_DEVICE_FLAG_ACTIVATED);
                } else {
                    ret = -100;
                }
            } else {
                ret = -100;
            }
        }

        if (ret == 0) {
            if ((dev->flag & LT_DEVICE_FLAG_STANDALONE) != 0u) {
                if (dev->ref_count > 0u) {
                    ret = -200;
                }
            }
        }

        if (ret == 0) {
            if (dev->open != NULL) {
                ret = dev->open(dev, oflag);
                if (ret == 0) {
                    dev->ref_count++;
                    dev->open_flag = (uint16_t)(dev->open_flag | oflag);
                } else {
                    ret = -100;
                }
            } else {
                ret = -100;
            }
        }
    }
    return ret;
}

// cppcheck-suppress misra-c2012-8.7
int32_t lt_dev_close(struct lt_dev_s* dev)
{
    int32_t ret = 0;

    if (dev == NULL) {
        ret = -1;
    } else if (dev->close != NULL) {
        if (dev->ref_count > 0u) {
            dev->ref_count--;
            if (dev->ref_count == 0u) {
                ret = dev->close(dev);
                dev->open_flag = 0x00;
            } else {
                ret = 0;
            }
        }
    } else {
        ret = 0;
    }

    return ret;
}

// cppcheck-suppress misra-c2012-8.7
int32_t lt_dev_read(struct lt_dev_s* dev, void* buffer, int32_t size, int32_t pos)
{
    int32_t ret;

    if (dev == NULL) {
        ret = -1;
    } else if (dev->read != NULL) {
        ret = dev->read(dev, buffer, size, pos);
    } else {
        ret = -1;
    }

    return ret;
}

// cppcheck-suppress misra-c2012-8.7
int32_t lt_dev_write(struct lt_dev_s* dev, const void* buffer, int32_t size, int32_t pos)
{
    int32_t ret = -1;

    if (dev != NULL) {
        if (dev->write != NULL) {
            ret = dev->write(dev, buffer, size, pos);
        }
    }

    return ret;
}

// cppcheck-suppress misra-c2012-8.7
int32_t lt_dev_ioctl(struct lt_dev_s* dev, uint32_t cmd, void* args)
{
    int32_t ret;

    if (dev == NULL) {
        ret = -1;
    } else if (dev->ioctl != NULL) {
        ret = dev->ioctl(dev, cmd, args);
    } else {
        ret = -1;
    }

    return ret;
}

// cppcheck-suppress misra-c2012-8.7
int32_t lt_dev_get_list_info(struct lt_dev_s *dev, int32_t index)
{
    int32_t i;
    int32_t count = 0;
    int32_t ret = -2;

    if ((dev == NULL) || (index < 0) || (index >= (int32_t)LT_DEV_NUM_MAX)) {
        ret = -1;
    } else {
        lt_enter_critical();
        for (i = 0; i < LT_DEV_NUM_MAX; i++) {
            if (device_address_list[i] != NULL) {
                if (count == index) {
                    (void)memcpy(dev, device_address_list[i], sizeof(struct lt_dev_s));
                    ret = 0;
                    break;
                }
                count++;
            }
        }
        lt_exit_critical();
    }

    return ret;
}
