/**
 * @file    drv_serial.h
 * @brief   STM32H743VGT6 串口 (UART/USART) 驱动头文件
 * @author  LitOS Team
 * @date    2024
 *
 * @details 使用 STM32H7 LL 库驱动 USART 外设。
 *          支持 UART4/UART5/USART1~USART6/UART7/UART8。
 *          提供引脚预定义宏和串口数据结构定义。
 */

#ifndef _DRV_SERIAL_STM32H711X_H_
#define _DRV_SERIAL_STM32H711X_H_

#include "stm32h7xx_ll_rcc.h"
#include "stm32h7xx_ll_bus.h"
#include "stm32h7xx_ll_usart.h"
#include "stm32h7xx_ll_gpio.h"
#include "stm32h7xx_ll_dma.h"
#include "device.h"
#include "serial.h"
#include "drv_gpio.h"

/* 串口引脚预定义宏 */

/** @brief UART4 TXD 引脚定义：PB9, AF8 */
#define STM32H7XX_UART4_TXD_PIN1  {LL_GPIO_PIN_9, GPIOB, LL_GPIO_AF_8, LL_AHB4_GRP1_PERIPH_GPIOB}
/** @brief UART4 RXD 引脚定义：PB8, AF8 */
#define STM32H7XX_UART4_RXD_PIN1  {LL_GPIO_PIN_8, GPIOB, LL_GPIO_AF_8, LL_AHB4_GRP1_PERIPH_GPIOB}

/** @brief UART4 完整配置数据 */
#define STM32H7XX_UART4_DATA      {UART4, LL_APB1_GRP1_PERIPH_UART4, LL_APB1_GRP1_EnableClock, NULL, NULL, 9,  0, 0x00, UART4_IRQn,NULL,NULL}

/**
 * @brief STM32H7 串口 (UART) 数据结构
 *
 * 描述一个 UART/USART 外设的完整配置，包括外设基址、时钟、GPIO 引脚、
 * 中断优先级、接收缓冲和 IRQ 号。
 */
struct stm32h7xx_uart_data_s{
    USART_TypeDef                 *USARTx;           /**< USART 外设基址 */
    uint32_t                       clock;            /**< 外设时钟使能掩码 */
    void                         (*enable_clock)(uint32_t Periphs); /**< 时钟使能函数指针 */
    struct stm32h7xx_gpio_s       *txd;              /**< TXD 引脚配置指针 */
	struct stm32h7xx_gpio_s       *rxd;              /**< RXD 引脚配置指针 */
    uint8_t                        irq_pre_pri;      /**< 中断抢占优先级 */
	uint8_t                        irq_sub_pri;      /**< 中断子优先级 */
    uint32_t                       new_data_from_int; /**< 中断接收的新数据（高8位为标志位，低8位为数据） */
    IRQn_Type                      irq;              /**< IRQ 通道号 */
};

/* 函数声明 */

/**
 * @brief 注册串口设备到 LiteOS 串口框架
 * @param name  设备名称字符串
 * @param serial 串口设备结构体指针
 * @param uart  串口私有数据指针
 * @param flag  设备打开标志
 */
void stm32h7xx_serial_register(char *name,struct lt_serial_s *serial,struct stm32h7xx_uart_data_s *uart,uint16_t flag);

#endif /* _DRV_SERIAL_STM32H711X_H_ */
