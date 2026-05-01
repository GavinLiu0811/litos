/**
 * @file    drv_serial.c
 * @brief   STM32H743VGT6 串口 (UART/USART) 驱动实现
 * @author  LitOS Team
 * @date    2024
 *
 * @details 使用 STM32H7 LL 库实现 USART 收发驱动。
 *          支持 USART1~USART6、UART4、UART5、UART7、UART8 共 8 个串口。
 *          提供 GPIO 初始化、串口配置、轮询收发、中断收发、
 *          中断使能/禁能、IRQ 处理函数等功能。
 *          支持中断接收、发送完成和空闲线中断。
 *
 * ChangeLog:
 * - 2024: 初始版本
 */

#include "drv_serial.h"
#include "device.h"
#include "serial.h"
#include "irq.h"

/**
 * @brief 初始化 UART GPIO 引脚（复用模式）
 * @param port 串口数据指针
 *
 * @details 配置 TXD 和 RXD 引脚为复用推挽输出/输入模式，
 *          使能对应 GPIO 端口的 AHB4 时钟。
 */
void stm32h7xx_uart_gpio_init(struct stm32h7xx_uart_data_s *port)
{
    LL_GPIO_InitTypeDef   GPIO_InitStruct  = {0};
    
	LL_AHB4_GRP1_EnableClock(port->txd->clock);
    LL_AHB4_GRP1_EnableClock(port->rxd->clock);
    
    GPIO_InitStruct.Pin        = port->txd->pin;
    GPIO_InitStruct.Mode       = LL_GPIO_MODE_ALTERNATE;
    GPIO_InitStruct.Speed      = LL_GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.Pull       = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Alternate  = port->txd->alternate;
    LL_GPIO_Init(port->txd->port, &GPIO_InitStruct);
    
    GPIO_InitStruct.Pin   = port->rxd->pin;
    GPIO_InitStruct.Alternate  = port->rxd->alternate;
    LL_GPIO_Init(port->rxd->port, &GPIO_InitStruct);
}	
	
/**
 * @brief 配置串口参数（波特率、数据位、停止位、校验）
 * @param serial 串口设备结构体指针
 * @param cfg    串口配置参数指针
 * @return 成功返回 0，使能时钟失败返回 -1
 */
int32_t stm32h7xx_uart_config(struct lt_serial_s *serial,struct lt_serial_cfg_s *cfg)
{
	struct stm32h7xx_uart_data_s *port = (struct stm32h7xx_uart_data_s *)serial->priv;
    LL_USART_InitTypeDef  USART_InitStruct = {0};
	
	if(port->enable_clock != NULL){
		port->enable_clock(port->clock);
	}else{
		return -1;
	}
    
    USART_InitStruct.BaudRate   = cfg->buad_rate;

    if (cfg->data_bits == DATA_BITS_8)
        USART_InitStruct.DataWidth  = LL_USART_DATAWIDTH_8B;

    if (cfg->stop_bits == STOP_BITS_1)
        USART_InitStruct.StopBits   = LL_USART_STOPBITS_1;
    else if (cfg->stop_bits == STOP_BITS_2)
        USART_InitStruct.StopBits   = LL_USART_STOPBITS_2;
    
    if(cfg->parity == PARITY_EVEN)
        USART_InitStruct.Parity     = LL_USART_PARITY_EVEN;
    else if(cfg->parity == PARITY_ODD)
        USART_InitStruct.Parity     = LL_USART_PARITY_ODD;
    else 
        USART_InitStruct.Parity     = LL_USART_PARITY_NONE;
    
    USART_InitStruct.TransferDirection   = LL_USART_DIRECTION_TX_RX;
    USART_InitStruct.HardwareFlowControl = LL_USART_HWCONTROL_NONE;
    USART_InitStruct.OverSampling        = LL_USART_OVERSAMPLING_16;
	
	LL_USART_Disable(port->USARTx);
    LL_USART_Init(port->USARTx, &USART_InitStruct);
    LL_USART_ConfigAsyncMode(port->USARTx);
	LL_USART_Enable(port->USARTx);
    
	return 0;
}

/**
 * @brief 配置串口中断（NVIC 优先级和使能）
 * @param serial 串口设备结构体指针
 *
 * @details 设置 USART 中断优先级，使能 NVIC 中断，
 *          初始禁用所有 USART 中断并清除发送完成标志。
 */
static void stm32h7xx_uart_irq_config(struct lt_serial_s *serial)
{   
    struct stm32h7xx_uart_data_s *port = (struct stm32h7xx_uart_data_s *)serial->priv;

    NVIC_SetPriority(port->irq, NVIC_EncodePriority(NVIC_GetPriorityGrouping(),port->irq_pre_pri, port->irq_sub_pri));
    NVIC_EnableIRQ(port->irq);
	
	LL_USART_DisableIT_TXE(port->USARTx);
    LL_USART_DisableIT_TC(port->USARTx);
    LL_USART_DisableIT_RXNE(port->USARTx);
	/* clear interrupt */
    LL_USART_ClearFlag_TC(port->USARTx);
}

/**
 * @brief 串口初始化（GPIO + 配置 + 中断）
 * @param serial 串口设备结构体指针
 * @return 成功返回 0，使能时钟失败返回 -1
 */
int32_t stm32h7_uart_init(struct lt_serial_s *serial)
{
	struct stm32h7xx_uart_data_s *port = (struct stm32h7xx_uart_data_s *)serial->priv;
	LL_USART_InitTypeDef  USART_InitStruct = {0};
	
	stm32h7xx_uart_gpio_init(port);
	
	if(port->enable_clock != NULL){
		port->enable_clock(port->clock);
	}else{
		return -1;
	}

    stm32h7xx_uart_config(serial, &serial->cfg);
    stm32h7xx_uart_irq_config(serial);

	return 0;
}

/**
 * @brief 串口发送单个字符（轮询模式）
 * @param serial 串口设备结构体指针
 * @param ch     要发送的字符
 * @return 成功返回 1
 *
 * @details 等待发送数据寄存器空，然后写入数据。
 */
int32_t stm32h7_putc(struct lt_serial_s *serial,unsigned char ch)
{
    struct stm32h7xx_uart_data_s *port = (struct stm32h7xx_uart_data_s *)serial->priv;
	
	while(!LL_USART_IsActiveFlag_TXE(port->USARTx));
    LL_USART_TransmitData8(port->USARTx,ch);
	return 1;
}

/**
 * @brief 串口接收单个字符（轮询 + 中断缓存）
 * @param serial 串口设备结构体指针
 * @param ch     接收字符的缓冲区指针
 * @return 成功返回 1，无数据返回 0
 *
 * @details 优先检查 RXNE 标志位读取硬件接收数据寄存器；
 *          若无硬件数据则检查中断接收缓存 (new_data_from_int)。
 */
int32_t stm32h7_getc(struct lt_serial_s *serial,unsigned char *ch)
{
    struct stm32h7xx_uart_data_s *port = (struct stm32h7xx_uart_data_s *)serial->priv;
	
    if(LL_USART_IsActiveFlag_RXNE(port->USARTx) != RESET)
    {
        *ch = LL_USART_ReceiveData8(port->USARTx);
        port->new_data_from_int = 0;
		return 1;
    }
    
	if(port->new_data_from_int & 0x10000000){
		*ch = port->new_data_from_int & 0x00000ff;
		port->new_data_from_int = 0;
		return 1;
	}
	return 0;
}

/**
 * @brief 使能串口中断
 * @param serial 串口设备结构体指针
 * @param irq    中断类型 (SERIAL_INT_TXDONE / SERIAL_INT_RXDONE / SERIAL_INT_IDLE)
 */
void stm32h7_enable_irq(struct lt_serial_s *serial, int32_t irq)
{
	struct stm32h7xx_uart_data_s *port = (struct stm32h7xx_uart_data_s *)serial->priv;
	if(irq == SERIAL_INT_TXDONE){
        LL_USART_EnableIT_TC(port->USARTx);
	}else if(irq == SERIAL_INT_RXDONE){
		LL_USART_EnableIT_RXNE(port->USARTx);
    }else if(irq == SERIAL_INT_IDLE){
        LL_USART_EnableIT_IDLE(port->USARTx);
    }
}

/**
 * @brief 禁用串口中断
 * @param serial 串口设备结构体指针
 * @param irq    中断类型 (SERIAL_INT_TXDONE / SERIAL_INT_RXDONE / SERIAL_INT_IDLE)
 */
void stm32h7_disable_irq(struct lt_serial_s *serial,int32_t irq)
{
	struct stm32h7xx_uart_data_s *port = (struct stm32h7xx_uart_data_s *)serial->priv;
	if(irq == SERIAL_INT_TXDONE){
		LL_USART_DisableIT_TC(port->USARTx);
	}else if(irq == SERIAL_INT_RXDONE){
		LL_USART_DisableIT_RXNE(port->USARTx);
	}else if(irq == SERIAL_INT_IDLE){
        LL_USART_DisableIT_IDLE(port->USARTx);
    }
}

/** @brief 全局串口设备指针数组，按索引 0~7 对应各 USART/UART */
struct lt_serial_s           *stm32_serial[8];

/**
 * @brief 注册串口设备到 LiteOS 串口框架
 * @param name   设备名称字符串
 * @param serial 串口设备结构体指针
 * @param uart   串口私有数据指针
 * @param flag   设备打开标志
 *
 * @details 绑定串口操作函数，并将串口设备注册到全局数组和串口框架。
 *          根据 USARTx 的类型自动分配数组索引 (USART1=0 ~ UART8=7)。
 */
void stm32h7xx_serial_register(char *name,struct lt_serial_s *serial,struct stm32h7xx_uart_data_s *uart,uint16_t flag)
{	
	serial->putc         = stm32h7_putc;
	serial->getc         = stm32h7_getc;
	serial->enable_irq   = stm32h7_enable_irq;
	serial->disable_irq  = stm32h7_disable_irq; 
	serial->init         = stm32h7_uart_init;
	serial->configure    = stm32h7xx_uart_config;
	serial->cfg          = serial_default_cfg;
	serial->priv         = uart;
    
	if(uart->USARTx == USART1){
		stm32_serial[0] = serial;
	}
	
	if(uart->USARTx == USART2){
		stm32_serial[1] = serial;
	}
	
	if(uart->USARTx == USART3){
		stm32_serial[2] = serial;
	}
	
	if(uart->USARTx == UART4){
		stm32_serial[3] = serial;
	}
	
	if(uart->USARTx == UART5){
		stm32_serial[4] = serial;
	}
	
	if(uart->USARTx == USART6){
		stm32_serial[5] = serial;
	}
	
	serial_device_register(serial,name,flag);
}

/**
 * @brief 通用 UART 中断处理函数
 * @param serial 串口设备结构体指针
 *
 * @details 检查并处理以下中断事件:
 *          - RXDONE: 接收数据寄存器非空中断，读取数据存入中断缓存
 *          - TXDONE: 发送完成中断
 *          - IDLE:   空闲线中断（需使能后生效）
 */
void uart_irq_handler(struct lt_serial_s *serial)
{
    struct stm32h7xx_uart_data_s *port = (struct stm32h7xx_uart_data_s *)serial->priv;
    
    if(LL_USART_IsActiveFlag_RXNE(port->USARTx) != RESET){
        port->new_data_from_int  = 0x10000000;
		port->new_data_from_int |= (LL_USART_ReceiveData8(port->USARTx) & 0x0000ffff);
        serial_isr(serial, SERIAL_INT_RXDONE);
    }
    
    if(LL_USART_IsActiveFlag_TC(port->USARTx) != RESET){
        serial_isr(serial, SERIAL_INT_TXDONE);
        LL_USART_ClearFlag_TC(port->USARTx);
    }

    if(LL_USART_IsEnabledIT_IDLE(port->USARTx) == SET){
        if(LL_USART_IsActiveFlag_IDLE(port->USARTx) != RESET){
            serial_isr(serial, SERIAL_INT_IDLE);
            LL_USART_ClearFlag_IDLE(port->USARTx);
        }
    }
}

/**
 * @brief USART1 中断服务函数
 */
void USART1_IRQHandler(void)
{
	/* enter interrupt */
    lt_enter_interrupt();
    uart_irq_handler(stm32_serial[0]);
    /* exit interrupt */
    lt_exit_interrupt();
}

/**
 * @brief USART2 中断服务函数
 */
void USART2_IRQHandler(void)
{
	/* enter interrupt */
    lt_enter_interrupt();
    uart_irq_handler(stm32_serial[1]);
    /* exit interrupt */
    lt_exit_interrupt();
}

/**
 * @brief USART3 中断服务函数
 */
void USART3_IRQHandler(void)
{
	/* enter interrupt */
    lt_enter_interrupt();
    uart_irq_handler(stm32_serial[2]);
    /* exit interrupt */
    lt_exit_interrupt();
}

/**
 * @brief UART4 中断服务函数
 */
void UART4_IRQHandler(void)
{
	/* enter interrupt */
    lt_enter_interrupt();
    uart_irq_handler(stm32_serial[3]);
    /* exit interrupt */
    lt_exit_interrupt();
}

/**
 * @brief UART5 中断服务函数
 */
void UART5_IRQHandler(void)
{

	/* enter interrupt */
    lt_enter_interrupt();	
    uart_irq_handler(stm32_serial[4]);
    /* exit interrupt */
    lt_exit_interrupt();
}

/**
 * @brief USART6 中断服务函数
 */
void USART6_IRQHandler(void)
{   
	/* enter interrupt */
    lt_enter_interrupt();
    uart_irq_handler(stm32_serial[5]);
    /* exit interrupt */
    lt_exit_interrupt();
}

/**
 * @brief UART7 中断服务函数
 *
 * @note 当前 UART7 与 UART8 共享 stm32_serial[7] 指针。
 */
void UART7_IRQHandler(void)
{
    /* enter interrupt */
    lt_enter_interrupt(); 
    uart_irq_handler(stm32_serial[7]);
    /* exit interrupt */
    lt_exit_interrupt();
}

/**
 * @brief UART8 中断服务函数
 *
 * @note 当前 UART7 与 UART8 共享 stm32_serial[7] 指针。
 */
void UART8_IRQHandler(void)
{  
	/* enter interrupt */
    lt_enter_interrupt();
    uart_irq_handler(stm32_serial[7]);
    /* exit interrupt */
    lt_exit_interrupt();
}
