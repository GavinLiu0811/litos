#include "drv_serial.h"
#include <libopencm3/stm32/usart.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/dma.h>
#include <libopencm3/cm3/nvic.h>
#include "ringbuffer.h"

/* 环形缓冲区大小 */
#define UART_RX_BUFFER_SIZE 256
#define UART_TX_BUFFER_SIZE 256

/* 每个UART的环形缓冲区 */
static struct ring_buffer_s uart_rx_buffer[8];
static struct ring_buffer_s uart_tx_buffer[8];
static uint8_t uart_rx_buffer_mem[8][UART_RX_BUFFER_SIZE];
static uint8_t uart_tx_buffer_mem[8][UART_TX_BUFFER_SIZE];

/* UART中断处理函数 */
static void uart_isr(uint8_t uart_index)
{
    uint32_t uart = 0;
    uint8_t data;

    /* 获取UART基地址 */
    switch (uart_index) {
        case 0: uart = USART1; break;
        case 1: uart = USART2; break;
        case 2: uart = USART3; break;
        case 3: uart = UART4; break;
        case 4: uart = UART5; break;
        case 5: uart = USART6; break;
        case 6: uart = UART7; break;
        case 7: uart = UART8; break;
        default: return;
    }

    /* 接收中断 */
    if (usart_get_interrupt_source(uart, USART_ISR_RXNE)) {
        data = usart_recv(uart);
        ring_buffer_put(&uart_rx_buffer[uart_index], data);
    }

    /* 发送中断 */
    if (usart_get_interrupt_source(uart, USART_ISR_TXE)) {
        if (ring_buffer_get(&uart_tx_buffer[uart_index], &data) == 0) {
            usart_send(uart, data);
        } else {
            usart_disable_tx_interrupt(uart);
        }
    }
}

/* UART1中断处理函数 */
void usart1_isr(void)
{
    uart_isr(0);
}

/* UART2中断处理函数 */
void usart2_isr(void)
{
    uart_isr(1);
}

/* UART3中断处理函数 */
void usart3_isr(void)
{
    uart_isr(2);
}

/* UART4中断处理函数 */
void uart4_isr(void)
{
    uart_isr(3);
}

/* UART5中断处理函数 */
void uart5_isr(void)
{
    uart_isr(4);
}

/* UART6中断处理函数 */
void usart6_isr(void)
{
    uart_isr(5);
}

/* UART7中断处理函数 */
void uart7_isr(void)
{
    uart_isr(6);
}

/* UART8中断处理函数 */
void uart8_isr(void)
{
    uart_isr(7);
}

/* 串口初始化 */
static int uart_init(struct lt_serial_s *serial)
{
    struct stm32h7xx_uart_data_s *uart_data = (struct stm32h7xx_uart_data_s *)serial->private_data;
    uint32_t uart = uart_data->uart;
    uint32_t baudrate = serial->baudrate;
    uint32_t databits = serial->databits;
    uint32_t stopbits = serial->stopbits;
    uint32_t parity = serial->parity;
    uint32_t flow_ctrl = serial->flow_ctrl;

    /* 初始化环形缓冲区 */
    ring_buffer_init(&uart_rx_buffer[uart_data->irq - NVIC_USART1_IRQ], uart_rx_buffer_mem[uart_data->irq - NVIC_USART1_IRQ], UART_RX_BUFFER_SIZE);
    ring_buffer_init(&uart_tx_buffer[uart_data->irq - NVIC_USART1_IRQ], uart_tx_buffer_mem[uart_data->irq - NVIC_USART1_IRQ], UART_TX_BUFFER_SIZE);

    /* 配置GPIO */
    if (uart_data->txd) {
        gpio_mode_setup(uart_data->txd->port, GPIO_MODE_AF, GPIO_PUPD_NONE, uart_data->txd->pin);
        gpio_set_af(uart_data->txd->port, uart_data->txd->af, uart_data->txd->pin);
    }
    if (uart_data->rxd) {
        gpio_mode_setup(uart_data->rxd->port, GPIO_MODE_AF, GPIO_PUPD_NONE, uart_data->rxd->pin);
        gpio_set_af(uart_data->rxd->port, uart_data->rxd->af, uart_data->rxd->pin);
    }

    /* 配置UART */
    usart_set_baudrate(uart, baudrate);
    usart_set_databits(uart, databits);
    usart_set_stopbits(uart, stopbits);
    usart_set_parity(uart, parity);
    usart_set_flow_control(uart, flow_ctrl);
    usart_set_mode(uart, USART_MODE_TX_RX);

    /* 使能UART */
    usart_enable(uart);

    /* 配置中断 */
    nvic_set_priority(uart_data->irq, uart_data->irq_pre_pri);
    nvic_enable_irq(uart_data->irq);
    usart_enable_rx_interrupt(uart);

    return 0;
}

/* 串口读取 */
static int uart_read(struct lt_serial_s *serial, void *buffer, size_t size)
{
    struct stm32h7xx_uart_data_s *uart_data = (struct stm32h7xx_uart_data_s *)serial->private_data;
    uint8_t *buf = (uint8_t *)buffer;
    size_t i;

    for (i = 0; i < size; i++) {
        if (ring_buffer_get(&uart_rx_buffer[uart_data->irq - NVIC_USART1_IRQ], &buf[i]) != 0) {
            break;
        }
    }

    return i;
}

/* 串口写入 */
static int uart_write(struct lt_serial_s *serial, const void *buffer, size_t size)
{
    struct stm32h7xx_uart_data_s *uart_data = (struct stm32h7xx_uart_data_s *)serial->private_data;
    uint32_t uart = uart_data->uart;
    const uint8_t *buf = (const uint8_t *)buffer;
    size_t i;

    for (i = 0; i < size; i++) {
        if (ring_buffer_put(&uart_tx_buffer[uart_data->irq - NVIC_USART1_IRQ], buf[i]) != 0) {
            break;
        }
    }

    if (i > 0) {
        usart_enable_tx_interrupt(uart);
    }

    return i;
}

/* 串口控制 */
static int uart_control(struct lt_serial_s *serial, int cmd, void *arg)
{
    struct stm32h7xx_uart_data_s *uart_data = (struct stm32h7xx_uart_data_s *)serial->private_data;
    uint32_t uart = uart_data->uart;

    switch (cmd) {
        case SERIAL_CTRL_SET_BAUDRATE:
            usart_set_baudrate(uart, *(uint32_t *)arg);
            break;
        case SERIAL_CTRL_SET_DATABITS:
            usart_set_databits(uart, *(uint32_t *)arg);
            break;
        case SERIAL_CTRL_SET_STOPBITS:
            usart_set_stopbits(uart, *(uint32_t *)arg);
            break;
        case SERIAL_CTRL_SET_PARITY:
            usart_set_parity(uart, *(uint32_t *)arg);
            break;
        case SERIAL_CTRL_SET_FLOWCTRL:
            usart_set_flow_control(uart, *(uint32_t *)arg);
            break;
        default:
            return -1;
    }

    return 0;
}

/* 串口设备操作结构体 */
static const struct lt_serial_ops_s uart_ops = {
    .init = uart_init,
    .read = uart_read,
    .write = uart_write,
    .control = uart_control,
};

/* 注册串口设备 */
void stm32h7_serial_register(char *name, struct lt_serial_s *serial, struct stm32h7xx_uart_data_s *uart, uint16_t flag)
{
    serial->ops = &uart_ops;
    serial->private_data = uart;
    serial->flag = flag;
    serial->baudrate = 115200;
    serial->databits = 8;
    serial->stopbits = 1;
    serial->parity = 0;
    serial->flow_ctrl = 0;

    lt_device_register(&serial->parent, name, flag);
} 