#include "drv_spi.h"
#include <libopencm3/stm32/spi.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>

/* SPI初始化 */
static int spi_init(struct lt_spi_adapter_s *spi_bus)
{
    struct stm32h7xx_spi_adapter_s *spi = (struct stm32h7xx_spi_adapter_s *)spi_bus->private_data;

    /* 使能SPI时钟 */
    rcc_periph_clock_enable(spi->rcc);

    /* 配置GPIO */
    if (spi->mosi) {
        gpio_mode_setup(spi->mosi->port, spi->mosi->mode, spi->mosi->pull_up_down, spi->mosi->pin);
        gpio_set_af(spi->mosi->port, spi->mosi->af, spi->mosi->pin);
    }
    if (spi->miso) {
        gpio_mode_setup(spi->miso->port, spi->miso->mode, spi->miso->pull_up_down, spi->miso->pin);
        gpio_set_af(spi->miso->port, spi->miso->af, spi->miso->pin);
    }
    if (spi->sck) {
        gpio_mode_setup(spi->sck->port, spi->sck->mode, spi->sck->pull_up_down, spi->sck->pin);
        gpio_set_af(spi->sck->port, spi->sck->af, spi->sck->pin);
    }

    /* 配置SPI */
    spi_reset(spi->spi);
    spi_init_master(spi->spi, spi->baudrate, spi->cpol, spi->cpha, spi->databits, spi->nss);
    spi_enable(spi->spi);

    return 0;
}

/* SPI传输 */
static int spi_xfer(struct lt_spi_adapter_s *spi_bus, struct lt_spi_message_s *message)
{
    struct stm32h7xx_spi_adapter_s *spi = (struct stm32h7xx_spi_adapter_s *)spi_bus->private_data;
    uint8_t *tx_buf = message->send_buf;
    uint8_t *rx_buf = message->recv_buf;
    uint32_t len = message->length;
    uint32_t i;

    for (i = 0; i < len; i++) {
        /* 等待发送缓冲区为空 */
        while (!(SPI_SR(spi->spi) & SPI_SR_TXE))
            ;

        /* 发送数据 */
        if (tx_buf) {
            spi_send8(spi->spi, tx_buf[i]);
        } else {
            spi_send8(spi->spi, 0);
        }

        /* 等待接收缓冲区非空 */
        while (!(SPI_SR(spi->spi) & SPI_SR_RXNE))
            ;

        /* 接收数据 */
        if (rx_buf) {
            rx_buf[i] = spi_read8(spi->spi);
        } else {
            spi_read8(spi->spi);
        }
    }

    return len;
}

/* SPI控制 */
static int spi_control(struct lt_spi_adapter_s *spi_bus, int cmd, void *arg)
{
    struct stm32h7xx_spi_adapter_s *spi = (struct stm32h7xx_spi_adapter_s *)spi_bus->private_data;

    switch (cmd) {
        case SPI_CTRL_SET_MODE:
            spi_set_mode(spi->spi, *(uint32_t *)arg);
            break;
        case SPI_CTRL_SET_BAUDRATE:
            spi_set_baudrate_prescaler(spi->spi, *(uint32_t *)arg);
            break;
        case SPI_CTRL_SET_DATABITS:
            spi_set_data_size(spi->spi, *(uint32_t *)arg);
            break;
        case SPI_CTRL_SET_CPOL:
            spi_set_clock_polarity(spi->spi, *(uint32_t *)arg);
            break;
        case SPI_CTRL_SET_CPHA:
            spi_set_clock_phase(spi->spi, *(uint32_t *)arg);
            break;
        default:
            return -1;
    }

    return 0;
}

/* SPI设备操作结构体 */
static const struct lt_spi_ops_s spi_ops = {
    .init = spi_init,
    .xfer = spi_xfer,
    .control = spi_control,
};

/* 注册SPI设备 */
void stm32h7xx_spi_register(int index, struct lt_spi_adapter_s *spi_bus, struct stm32h7xx_spi_adapter_s *spi)
{
    spi_bus->ops = &spi_ops;
    spi_bus->private_data = spi;
    spi_bus->index = index;
} 