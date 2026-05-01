/**
 * @file    drv_soft_spi.c
 * @brief   STM32H743VGT6 软件模拟 SPI 驱动实现
 * @author  LitOS Team
 * @date    2024
 *
 * @details 使用 GPIO 位操作软件模拟 SPI 主模式时序。
 *          支持任意 GPIO 引脚，无需硬件 SPI 外设。
 *          使用 BSRR 寄存器高效控制 GPIO 电平，支持可配置延时以调整速率。
 *
 * ChangeLog:
 * - 2024: 初始版本
 */

#include "spi.h"
#include "stm32h7xx_ll_rcc.h"
#include "stm32h7xx_ll_bus.h"
#include "stm32h7xx_ll_spi.h"
#include "stm32h7xx.h"
#include "stm32h7xx_ll_gpio.h"
#include "drv_soft_spi.h"

/** @brief GPIO 置位宏（通过 BSRR 寄存器） */
#define GPIO_SET_PIN(PORT_PTR, PIN_MASK) \
    ((PORT_PTR)->BSRR = (PIN_MASK))

/** @brief GPIO 复位宏（通过 BSRR 寄存器，写入低 16 位） */
#define GPIO_RESET_PIN(PORT_PTR, PIN_MASK) \
    ((PORT_PTR)->BSRR = ((uint32_t)(PIN_MASK) << 16))

/** @brief 读取 GPIO 输入电平 */
#define GPIO_IS_INPUT_PIN_SET(PORT_PTR, PIN_MASK) \
    (((PORT_PTR)->IDR & (PIN_MASK)) != 0)

/**
 * @brief 软件 SPI 延时函数（纯循环忙等待）
 * @param ns 延时循环次数
 */
static inline void stm32h7_soft_spi_delay(uint32_t ns)
{
    for (volatile uint32_t i = 0; i < ns; ++i);
}

/**
 * @brief 软件 SPI 初始化
 * @param dev SPI 适配器结构体指针
 * @return 成功返回 0
 *
 * @details 配置 SCK 和 MOSI 为推挽输出，MISO 为上拉输入，
 *          默认拉低 SCK（CPOL=0），设置初始延时为 1000。
 */
static int32_t  stm32h7_soft_spi_init(struct lt_spi_adapter_s *dev)
{
    struct stm32h7xx_soft_spi_adapter_s *adpt = (struct stm32h7xx_soft_spi_adapter_s *)dev->user_data;

    LL_GPIO_InitTypeDef GPIO_InitStruct = {0};  
    
    LL_AHB4_GRP1_EnableClock(adpt->miso->clock);
    LL_AHB4_GRP1_EnableClock(adpt->mosi->clock);
    LL_AHB4_GRP1_EnableClock(adpt->sck->clock);
    
    // SCK 和 MOSI 为推挽输出
    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;

    GPIO_InitStruct.Pin = adpt->sck->pin;
    LL_GPIO_Init(adpt->sck->port, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = adpt->mosi->pin;
    LL_GPIO_Init(adpt->mosi->port, &GPIO_InitStruct);

    // MISO 为上拉输入
    GPIO_InitStruct.Pin = adpt->miso->pin;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_UP;
    LL_GPIO_Init(adpt->miso->port, &GPIO_InitStruct);

    adpt->delay = 1000;

    // 默认 SCK 低
    LL_GPIO_ResetOutputPin(adpt->sck->port, adpt->sck->pin);

	return 0;
}

/**
 * @brief 软件 SPI 单字节收发
 * @param dev       SPI 适配器结构体指针
 * @param data_out  待发送的字节数据
 * @return 接收到的字节数据
 *
 * @details 按 MSB 优先顺序逐位传输：在 SCK 上升沿之前设置 MOSI 数据，
 *          在 SCK 高电平时采样 MISO 数据。传输完成后 SCK 回到低电平。
 */
static uint8_t stm32h7_soft_spi_transfer_byte(struct lt_spi_adapter_s *dev, uint8_t data_out)
{
    struct stm32h7xx_soft_spi_adapter_s *adpt = (struct stm32h7xx_soft_spi_adapter_s *)dev->user_data;
    uint8_t data_in = 0;

    for (int i = 0; i < 8; ++i) {
        // 设置 MOSI
        if (data_out & 0x80)
            GPIO_SET_PIN(adpt->mosi->port, adpt->mosi->pin);
        else
            GPIO_RESET_PIN(adpt->mosi->port, adpt->mosi->pin);

        data_out <<= 1;

        // 拉高 SCK
        GPIO_SET_PIN(adpt->sck->port, adpt->sck->pin);
        if(adpt->delay > 0){
            stm32h7_soft_spi_delay(adpt->delay);
        }

        // 读 MISO
        data_in <<= 1;
        if (GPIO_IS_INPUT_PIN_SET(adpt->miso->port, adpt->miso->pin)){
            data_in |= 1;
        }

        // 拉低 SCK
        GPIO_RESET_PIN(adpt->sck->port, adpt->sck->pin);
        if(adpt->delay > 0){
            stm32h7_soft_spi_delay(adpt->delay);
        }
    }

    return data_in;
}

/**
 * @brief 配置软件 SPI 参数（速率计算）
 * @param dev SPI 适配器结构体指针
 * @param cfg SPI 配置参数指针
 *
 * @details 根据目标速率和 CPU 时钟（8MHz 估算）计算延时循环次数。
 *          当速率 >= 最大速率时延时设为 0（最快）。
 */
static void stm32h7_soft_spi_configure(struct lt_spi_adapter_s *dev,
                          struct lt_spi_cfg_s *cfg)
{
    struct stm32h7xx_soft_spi_adapter_s *adpt = (struct stm32h7xx_soft_spi_adapter_s *)dev->user_data;

    int32_t speed = cfg->speed;
    int32_t cpu_clock = 8000000; // 8MHz

    if(speed > adpt->max_speed){
        adpt->delay = 0;
    }else if(speed < adpt->max_speed || (adpt->max_speed / 2)){
        adpt->delay = 1;
    }else if(speed > 0){
        adpt->delay = cpu_clock / (cfg->speed);
    }else{
        adpt->delay = 10000;
    }
}

/**
 * @brief 软件 SPI 批量数据传输
 * @param dev SPI 适配器结构体指针
 * @param msg SPI 消息结构体指针（包含发送/接收缓冲区和长度）
 * @return 成功返回传输字节数
 *
 * @details 逐字节传输，支持只发送 (send_buffer != NULL, recv_buffer == NULL)、
 *          只接收 (send_buffer == NULL, 发送 0xFF) 和全双工三种模式。
 */
static int32_t stm32h7_soft_spi_transfer(struct lt_spi_adapter_s *dev, struct lt_spi_msg_s* msg)
{
    struct stm32h7xx_soft_spi_adapter_s *adpt = (struct stm32h7xx_soft_spi_adapter_s *)dev->user_data;

    uint32_t size = msg->length;
    const uint8_t * send_ptr = msg->send_buffer;
    uint8_t * recv_ptr = msg->recv_buffer;

    for(int i = 0; i < size; i++){
        uint8_t ch_tx = 0xFF;
        uint8_t ch_rx = 0xFF;

        if(send_ptr != NULL)
        {
            ch_tx = *send_ptr++;
        }

        ch_rx = stm32h7_soft_spi_transfer_byte(dev, ch_tx);
        
        if(recv_ptr != NULL)
        {
            *recv_ptr++ = ch_rx;
        }
    }

    return size;
}

/**
 * @brief 注册软件模拟 SPI 适配器到 LiteOS SPI 框架
 * @param bus_id        SPI 总线 ID
 * @param adapter       SPI 适配器结构体指针
 * @param adapter_data  软件 SPI 私有数据指针
 * @return 成功返回 0
 */
int32_t stm32h7xx_soft_spi_register(int32_t bus_id,struct lt_spi_adapter_s *adapter, struct stm32h7xx_soft_spi_adapter_s *adapter_data)
{
	adapter->init 		= stm32h7_soft_spi_init;
	adapter->configure 	= stm32h7_soft_spi_configure;
	adapter->transfer  	= stm32h7_soft_spi_transfer;
	adapter->owner      = NULL;
	adapter->user_data  = adapter_data;
	adapter->max_speed  = adapter_data->max_speed;
	
	spi_adapter_register(adapter, bus_id);
	
	return 0;
};
