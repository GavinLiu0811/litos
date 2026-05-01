#include "serial.h"
#include "thread.h"

struct lt_serial_cfg_s serial_default_cfg = {
    .buad_rate   = 115200,
    .data_bits  = DATA_BITS_8,
    .stop_bits  = STOP_BITS_1,
    .parity     = PARITY_NONE,
    .bit_order  = BIT_ORDER_LSB,
    .invert     = NRZ_NORMAL,
    .bufsz      = 0,
    .reserved   = 0,
};


/* Forward declarations for static functions */
static int32_t serial_init(struct lt_dev_s *dev);
static int32_t serial_open(struct lt_dev_s *dev, uint16_t oflag);
static int32_t serial_close(struct lt_dev_s *dev);
static int32_t serial_read(struct lt_dev_s *dev, void *buffer, int32_t buflen, int32_t pos);
static int32_t serial_write(struct lt_dev_s *dev, const void *buffer, int32_t buflen, int32_t pos);
static int32_t serial_ioctl(struct lt_dev_s *dev, uint32_t cmd, void *arg);

void serial_buffer_init(struct serial_buffer_s *buffer)
{
    buffer->head = 0;
    buffer->tail = 0;
}

int32_t serial_buffer_put(struct serial_buffer_s *buffer, const unsigned char *ch, int32_t size)
{
    int32_t i;
    int32_t ret;

    for (i = 0; i < size; i++) {
        buffer->buffer[buffer->head % SERIAL_BUFFER_LENGTH] = ch[i];
        buffer->head++;
    }

    /* discard oldest data when bufferd new data is large than buffer size */
    if ((buffer->head - buffer->tail) >= SERIAL_BUFFER_LENGTH) {
        buffer->tail = buffer->head - SERIAL_BUFFER_LENGTH;
    }

    if (buffer->head > (SERIAL_BUFFER_LENGTH * 10000)) {
        buffer->head -= SERIAL_BUFFER_LENGTH * 10000;
        buffer->tail -= SERIAL_BUFFER_LENGTH * 10000;
    }
    ret = i;
    return ret;
}

int32_t serial_buffer_get(struct serial_buffer_s *buffer, unsigned char *ch, int32_t size)
{
    int32_t i;
    int32_t ret;
    int32_t buffer_size = buffer->head - buffer->tail;
    int32_t get_size;

    if (buffer_size < 0) {
        buffer->head = 0;
        buffer->tail = 0;
        ret = -1;
    } else {
        get_size = (buffer_size > size) ? size : buffer_size;

        for (i = 0; i < get_size; i++) {
            ch[i] = buffer->buffer[buffer->tail % SERIAL_BUFFER_LENGTH];
            buffer->tail++;
        }
        ret = get_size;
    }
    return ret;
}

static int32_t serial_buffer_length(struct serial_buffer_s *buffer)
{
    return buffer->head - buffer->tail;
}

static int32_t serial_init(struct lt_dev_s *dev)
{
    int32_t ret = 0;
    // cppcheck-suppress misra-c2012-11.3
    struct lt_serial_s *serial = (struct lt_serial_s *)dev;

    if (serial == NULL) {
        ret = -1;
    } else {
        serial_buffer_init(&serial->recv_buffer);
        serial_buffer_init(&serial->send_buffer);

        if (serial->init != NULL) {
            ret = serial->init(serial);
        }

        if (ret == 0) {
            if (serial->configure != NULL) {
                serial->configure(serial, &serial_default_cfg);
            }
            serial->tx_done_sem = lt_semaphore_create(1);
            if (serial->tx_done_sem == NULL) {
                ret = -2;
            } else {
                (void)lt_semaphore_release(serial->tx_done_sem);
                serial->disable_irq(serial, SERIAL_INT_RXDONE);
                serial->disable_irq(serial, SERIAL_INT_TXDONE);
                serial->disable_irq(serial, SERIAL_INT_DMATXDONE);
                serial->disable_irq(serial, SERIAL_INT_DMARXDONE);
                serial->disable_irq(serial, SERIAL_INT_IDLE);

                if (serial->tx_dma_enabled == true) {
                    if (serial->dma_tx_init != NULL) {
                        serial->dma_tx_init(serial);
                        serial->enable_irq(serial, SERIAL_INT_DMATXDONE);
                    } else {
                        serial->tx_dma_enabled = false;
                    }
                }

                if (serial->rx_dma_enabled == true) {
                    if (serial->dma_rx_init != NULL) {
                        serial->dma_rx_init(serial);
                        serial->enable_irq(serial, SERIAL_INT_DMARXDONE);
                        serial->rx_dma_enabled = true;
                    } else {
                        serial->rx_dma_enabled = false;
                    }
                }

                if (serial->rx_dma_enabled == false) {
                    serial->enable_irq(serial, SERIAL_INT_RXDONE);
                }
            }
        } else {
            ret = -3;
        }
    }

    return ret;
}

static int32_t serial_open(struct lt_dev_s *dev, uint16_t oflag)
{
    int32_t ret;
    // cppcheck-suppress misra-c2012-11.3
    struct lt_serial_s *serial = (struct lt_serial_s *)dev;

    (void)oflag;

    if (serial == NULL) {
        ret = -1;
    } else {
        ret = 0;
    }

    return ret;
}

static int32_t serial_close(struct lt_dev_s *dev)
{
    int32_t ret;
    // cppcheck-suppress misra-c2012-11.3
    struct lt_serial_s *serial = (struct lt_serial_s *)dev;

    if (serial == NULL) {
        ret = -1;
    } else {
        ret = 0;
    }

    return ret;
}

static int32_t serial_read(struct lt_dev_s *dev, void *buffer, int32_t buflen, int32_t pos)
{
    int32_t ret;
    // cppcheck-suppress misra-c2012-11.3
    struct lt_serial_s *serial = (struct lt_serial_s *)dev;

    (void)pos;

    if (serial == NULL) {
        ret = -1;
    } else {
        lt_enter_critical();
        // cppcheck-suppress misra-c2012-11.5
        ret = serial_buffer_get(&serial->recv_buffer, (unsigned char *)buffer, buflen);
        lt_exit_critical();
    }

    return ret;
}

static int32_t serial_write(struct lt_dev_s *dev, const void *buffer, int32_t buflen, int32_t pos)
{
    int32_t ret = -1;
    // cppcheck-suppress misra-c2012-11.3
    struct lt_serial_s *serial = (struct lt_serial_s *)dev;

    (void)pos;

    if (serial != NULL) {
        if ((int)lt_semaphore_wait(serial->tx_done_sem, 5000) != (int)LT_OK) {
            ret = -1;
        } else {
            lt_enter_critical();
            // cppcheck-suppress misra-c2012-11.5
            ret = serial_buffer_put(&serial->send_buffer, (const unsigned char *)buffer, buflen);
            lt_exit_critical();

            if (serial->tx_dma_enabled != false) {
                if (serial->dma_tx_start != NULL) {
                    int32_t dma_size = (buflen > (int32_t)SERIAL_DMA_TX_BUFFER_LENGTH) ? (int32_t)SERIAL_DMA_TX_BUFFER_LENGTH : buflen;
                    (void)serial_buffer_get(&serial->send_buffer, serial->dma_tx_buffer, dma_size);
                    serial->dma_tx_start(serial, dma_size);
                }
            } else {
                unsigned char ch;
                (void)serial_buffer_get(&serial->send_buffer, &ch, 1);
                ret = serial->putc(serial, ch);
                serial->enable_irq(serial, SERIAL_INT_TXDONE);
            }
        }
    }

    return ret;
}

static int32_t serial_ioctl(struct lt_dev_s *dev, uint32_t cmd, void *arg)
{
    // cppcheck-suppress misra-c2012-11.3
    struct lt_serial_s *serial = (struct lt_serial_s *)dev;
    struct lt_serial_cfg_s *cfg;
    int32_t ret = -1;

    if (serial == NULL) {
        ret = -1;
    } else {
        switch (cmd) {
            case LT_DEVICE_CTRL_CONFIG:
                // cppcheck-suppress misra-c2012-11.5
                cfg = (struct lt_serial_cfg_s *)arg;
                if (cfg == NULL) {
                    ret = -1;
                } else if (serial->configure != NULL) {
                    ret = serial->configure(serial, cfg);
                } else {
                    ret = -1;
                }
                break;
            case LT_DEVICE_CTRL_FIFOFLUSH:
                serial->recv_buffer.tail = serial->recv_buffer.head;
                serial->send_buffer.tail = serial->send_buffer.head;
                break;
            default:
                break;
        }
    }
    return ret;
}

// cppcheck-suppress misra-c2012-8.7
void serial_isr(struct lt_serial_s *serial, int32_t event)
{
    unsigned char ch;

    switch (event) {
        case SERIAL_INT_TXDONE:
            if (serial->tx_dma_enabled == false) {
                if (serial_buffer_get(&serial->send_buffer, &ch, 1) == 1) {
                    serial->putc(serial, ch);
                } else {
                    /* all bytes in buffer are send by TC interrupt */
                    serial->disable_irq(serial, SERIAL_INT_TXDONE);
                    (void)lt_semaphore_release(serial->tx_done_sem);
                }
            }
            break;
        case SERIAL_INT_RXDONE:
            if (serial->rx_dma_enabled == false) {
                serial->getc(serial, &ch);
                (void)serial_buffer_put(&serial->recv_buffer, &ch, 1);
            } else {
                int len = SERIAL_DMA_RX_BUFFER_LENGTH - serial->dma_rx_get_data_length(serial);
                (void)serial_buffer_put(&(serial->recv_buffer), serial->dma_rx_buffer, len);
            }
            break;
        case SERIAL_INT_DMATXDONE:
            if (serial->tx_dma_enabled == true) {
                int32_t len = serial_buffer_get(&serial->send_buffer, serial->dma_tx_buffer, SERIAL_DMA_TX_BUFFER_LENGTH);
                if (len > 0) {
                    serial->dma_tx_start(serial, len);
                } else {
                    (void)lt_semaphore_release(serial->tx_done_sem);
                }
            }
            break;
        case SERIAL_INT_DMARXDONE:
            if (serial->rx_dma_enabled == true) {
                (void)serial_buffer_put(&(serial->recv_buffer), serial->dma_rx_buffer, SERIAL_DMA_RX_BUFFER_LENGTH);
            }
            break;
        default:
            break;
    };
}

// cppcheck-suppress misra-c2012-8.7
int32_t serial_device_register(struct lt_serial_s *serial, char *name, uint16_t flag)
{
    serial->dev.type   = LT_Device_Class_Char;
    serial->dev.init   = serial_init;
    serial->dev.open   = serial_open;
    serial->dev.close  = serial_close;
    serial->dev.read   = serial_read;
    serial->dev.write  = serial_write;
    serial->dev.ioctl  = serial_ioctl;

    serial->tx_dma_enabled = false;
    if ((flag & LT_DEVICE_FLAG_DMA_TX) != 0u) {
        if (serial->dma_tx_init != NULL) {
            serial->tx_dma_enabled = true;
        }
    }

    serial->rx_dma_enabled = false;
    if ((flag & LT_DEVICE_FLAG_DMA_RX) != 0u) {
        if ((serial->dma_rx_init != NULL) && \
            (serial->dma_rx_get_data_length != NULL) && \
            (serial->dma_tx_start != NULL)) {
            serial->rx_dma_enabled = true;
        }
    }

    int32_t register_ret = -1;
    if (serial->enable_irq != NULL) {
        register_ret = lt_dev_register(&serial->dev, name, flag);
    }
    return register_ret;
}

// cppcheck-suppress misra-c2012-8.7
void serial_device_unregister(struct lt_serial_s *serial, char *name, uint16_t flag)
{
    (void)name;
    (void)flag;
    (void)lt_dev_unregister(&serial->dev);
}
