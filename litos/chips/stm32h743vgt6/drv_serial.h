#ifndef _DRV_SERIAL_STM32H711X_H_
#define _DRV_SERIAL_STM32H711X_H_

#include "stm32h7xx_ll_rcc.h"
#include "stm32h7xx_ll_bus.h"
#include "stm32h7xx_ll_usart.h"
#include "stm32h7xx_ll_gpio.h"
#include "stm32h7xx_ll_dma.h"
#include "device.h"
#include "serial.h"

struct stm32h7xx_uart_gpio_s{
	uint32_t      pin;
	GPIO_TypeDef* port;
	uint32_t      alternate;
	uint32_t      clock;
};

#define STM32H7XX_UART4_TXD_PIN1  {LL_GPIO_PIN_9, GPIOB, LL_GPIO_AF_8, LL_AHB4_GRP1_PERIPH_GPIOB}
#define STM32H7XX_UART4_RXD_PIN1  {LL_GPIO_PIN_8, GPIOB, LL_GPIO_AF_8, LL_AHB4_GRP1_PERIPH_GPIOB}

#define STM32H7XX_UART4_DATA      {UART4, LL_APB1_GRP1_PERIPH_UART4, LL_APB1_GRP1_EnableClock, NULL, NULL, 9,  0, 0x00, UART4_IRQn,NULL,NULL}


struct stm32h7xx_uart_data_s{
    USART_TypeDef                 *USARTx;
    uint32_t                       clock;
    void                         (*enable_clock)(uint32_t Periphs);
    struct stm32h7xx_uart_gpio_s  *txd;
	struct stm32h7xx_uart_gpio_s  *rxd;
    uint8_t                        irq_pre_pri;
	uint8_t                        irq_sub_pri;   
    uint32_t                       new_data_from_int;
    IRQn_Type                      irq;	
};

void stm32h7xx_serial_register(char *name,struct lt_serial_s *serial,struct stm32h7xx_uart_data_s *uart,uint16_t flag);

#endif
