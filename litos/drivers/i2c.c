#include "i2c.h"

static struct lt_i2c_adapter_s *i2c_adapter_list[I2C_ADAPTER_NUM_MAX];

// cppcheck-suppress misra-c2012-8.7
void i2c_init(void)
{
    int i;
    lt_enter_critical();
    for (i = 0; i < I2C_ADAPTER_NUM_MAX; i++) {
        // cppcheck-suppress misra-c2012-11.4
        i2c_adapter_list[i] = (struct lt_i2c_adapter_s *)0;
    }
    lt_exit_critical();
}

// cppcheck-suppress misra-c2012-8.7
int i2c_adapter_register(struct lt_i2c_adapter_s *adpt, int port)
{
    int ret = -1;
    lt_enter_critical();
    if (i2c_adapter_list[port] == NULL) {
        adpt->lock = lt_mutex_create();
        ret = adpt->init(adpt);
        i2c_adapter_list[port] = adpt;
    } else {
        ret = -1;
    }
    lt_exit_critical();
    return ret;
}

// cppcheck-suppress misra-c2012-8.7
int i2c_device_register(struct lt_i2c_dev_s *i2c_dev, char *name, uint16_t flags)
{
    int ret = -1;

    if (i2c_dev != NULL) {
        i2c_dev->dev.type = LT_Device_Class_I2CDevice;
        ret = lt_dev_register(&(i2c_dev->dev), name, flags);
    }
    return ret;
}

// cppcheck-suppress misra-c2012-8.7
int i2c_transfer(struct lt_dev_s *dev, struct lt_i2c_msg_s *msg, int num)
{
    int i;
    int transferd = 0;
    int ret = -1;
    // cppcheck-suppress misra-c2012-11.3
    struct lt_i2c_dev_s  *i2c_dev = (struct lt_i2c_dev_s *)dev;
    struct lt_i2c_adapter_s *adpt = NULL;

    if (i2c_dev == NULL) {
        ret = -1;
    } else if (dev->type != LT_Device_Class_I2CDevice) {
        ret = -1;
    } else if ((i2c_dev->port < 0) || (i2c_dev->port >= I2C_ADAPTER_NUM_MAX)) {
        ret = -1;
    } else {
        lt_enter_critical();
        adpt = i2c_adapter_list[i2c_dev->port];
        lt_exit_critical();

        if (adpt == NULL) {
            ret = -1;
        } else if (adpt->lock == NULL) {
            ret = -1;
        } else {
            int lock_taken = (int)lt_mutex_take(adpt->lock, 10);
            if (lock_taken != (int)LT_OK) {
                ret = -1;
            } else {
                if (adpt->owner != i2c_dev) {
                    adpt->owner = i2c_dev;
                    if (adpt->configure != NULL) {
                        adpt->configure(adpt, &(i2c_dev->cfg));
                    }
                }

                for (i = 0; i < num; i++) {
                    msg[i].addr = i2c_dev->address;
                }

                transferd = adpt->transfer(adpt, msg, num);

                (void)lt_mutex_release(adpt->lock);
                ret = transferd;
            }
        }
    }
    return ret;
}

// cppcheck-suppress misra-c2012-8.7
lt_status i2c_configure(struct lt_dev_s *dev, struct lt_i2c_cfg_s *cfg)
{
    lt_status ret = LT_ERR;
    // cppcheck-suppress misra-c2012-11.3
    struct lt_i2c_dev_s  *i2c_dev = (struct lt_i2c_dev_s *)dev;
    struct lt_i2c_adapter_s *adpt = NULL;

    (void)cfg;

    if (i2c_dev != NULL) {
        if ((i2c_dev->port >= 0) && (i2c_dev->port < I2C_ADAPTER_NUM_MAX)) {
            lt_enter_critical();
            adpt = i2c_adapter_list[i2c_dev->port];
            lt_exit_critical();

            if (adpt != NULL) {
                int lock_taken = (int)lt_mutex_take(adpt->lock, 10);
                if (lock_taken == (int)LT_OK) {
                    adpt->configure(adpt, &(i2c_dev->cfg));
                    if (adpt->owner != i2c_dev) {
                        adpt->owner = i2c_dev;
                    }
                    (void)lt_mutex_release(adpt->lock);
                    ret = LT_OK;
                }
            }
        }
    }
    return ret;
}


// cppcheck-suppress misra-c2012-8.7
int lt_i2c_master_send(struct lt_dev_s *dev, uint8_t *buffer, int size)
{
    struct lt_i2c_msg_s msg;
    int result;

    msg.buff   = buffer;
    msg.length = size;
    msg.flags  = LT_I2C_WR;

    result = i2c_transfer(dev, &msg, 1);
    if (result > 0) {
        result = size;
    }
    return result;
}

// cppcheck-suppress misra-c2012-8.7
int lt_i2c_master_recv(struct lt_dev_s *dev, uint8_t *buffer, int size)
{
    struct lt_i2c_msg_s msg;
    int result;

    msg.buff   = buffer;
    msg.length = size;
    msg.flags  = LT_I2C_RD;

    result = i2c_transfer(dev, &msg, 1);
    if (result > 0) {
        result = size;
    }
    return result;
}

// cppcheck-suppress misra-c2012-8.7
int lt_i2c_read_from_addr(struct lt_dev_s *dev, uint8_t addr, uint8_t *buffer, int size)
{
    struct lt_i2c_msg_s msg[2];
    int result;
    uint8_t reg = addr;

    msg[0].buff   = &reg;
    msg[0].length = 1;
    msg[0].flags  = LT_I2C_WR;

    msg[1].buff   = buffer;
    msg[1].length = size;
    msg[1].flags  = LT_I2C_RD | LT_I2C_REPEATED_START;

    result = i2c_transfer(dev, msg, 2);
    if (result > 0) {
        result = size;
    }
    return result;
}

// cppcheck-suppress misra-c2012-8.7
int lt_i2c_write_to_addr(struct lt_dev_s *dev, uint8_t addr, uint8_t *buffer, int size)
{
    struct lt_i2c_msg_s msg;
    int ret;
    int write_len = 0;
    uint8_t write_buffer[LT_I2C_MSG_LEN_MAX + 1];
    int i;

    write_len = (size > LT_I2C_MSG_LEN_MAX) ? LT_I2C_MSG_LEN_MAX : size;

    write_buffer[0] = addr;
    for (i = 0; i < write_len; i++) {
        write_buffer[i + 1] = buffer[i];
    }

    msg.buff   = write_buffer;
    msg.length = write_len + 1;
    msg.flags  = LT_I2C_WR;

    ret = i2c_transfer(dev, &msg, 1);
    if (ret > 0) {
        ret = write_len;
    }
    return ret;
}

// cppcheck-suppress misra-c2012-8.7
int i2c_bus_scan(struct lt_dev_s *dev, uint8_t *found_devices, int max_devices)
{
    int count = 0;
    uint8_t dummy_data = 0;
    uint8_t addr;

    for (addr = 1u; addr < 127u; addr++) {
        struct lt_i2c_msg_s msg;
        // cppcheck-suppress misra-c2012-11.3
        struct lt_i2c_dev_s *i2c_dev = (struct lt_i2c_dev_s *)dev;
        uint16_t original_addr;
        int result;

        msg.addr = (uint16_t)addr;
        msg.flags = LT_I2C_WR;
        msg.buff = &dummy_data;
        msg.length = 0;

        original_addr = i2c_dev->address;
        i2c_dev->address = (uint16_t)addr;

        result = i2c_transfer(dev, &msg, 1);

        i2c_dev->address = original_addr;

        if (result >= 0) {
            if ((found_devices != NULL) && (count < max_devices)) {
                found_devices[count] = addr;
            }
            count++;
        }
    }

    return count;
}
