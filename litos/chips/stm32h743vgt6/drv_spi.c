/**
 * @file    drv_spi.c
 * @brief   STM32H743VGT6 硬件 SPI 驱动实现
 * @author  LitOS Team
 * @date    2024
 *
 * @details 使用 STM32H7 LL 库驱动硬件 SPI 外设 (SPI1/SPI2/SPI3)。
 *          支持全双工轮询传输、可配置波特率/极性/相位/位宽，
 *          内含超时和错误处理机制（MODF/OVR/UDR）。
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
#include "drv_spi.h"

/**
 * @brief SPI GPIO 引脚初始化（复用模式）
 * @param adpt 硬件 SPI 适配器数据指针
 *
 * @details 配置 SCK/MISO/MOSI 引脚为复用功能、高速推挽输出、
 *          无上下拉，并使用各自对应的复用功能号 (AF)。
 */
static void stm32h7_spi_gpio_init(struct stm32h7xx_spi_adapter_s *adpt)
{
    LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* 必须为每个实际端口开时钟 */
    LL_AHB4_GRP1_EnableClock(adpt->sck->clock);
    LL_AHB4_GRP1_EnableClock(adpt->miso->clock);
    LL_AHB4_GRP1_EnableClock(adpt->mosi->clock);

    GPIO_InitStruct.Mode        = LL_GPIO_MODE_ALTERNATE;
    GPIO_InitStruct.Speed       = LL_GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.OutputType  = LL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.Pull        = LL_GPIO_PULL_NO;

    GPIO_InitStruct.Pin = adpt->sck->pin;
    GPIO_InitStruct.Alternate = adpt->sck->alternate;
    LL_GPIO_Init(adpt->sck->port, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = adpt->miso->pin;
    GPIO_InitStruct.Alternate = adpt->miso->alternate;
    LL_GPIO_Init(adpt->miso->port, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = adpt->mosi->pin;
    GPIO_InitStruct.Alternate = adpt->mosi->alternate;
    LL_GPIO_Init(adpt->mosi->port, &GPIO_InitStruct);
}

/**
 * @brief SPI 使能与基础配置
 * @param dev SPI 适配器结构体指针
 * @return 成功返回 0
 *
 * @details 复位并使能 SPI 外设时钟，配置 SPI123 内核时钟源为 PLL1Q，
 *          初始化 GPIO 复用引脚，配置 SPI 为全双工主模式、8位数据、
 *          CPOL=0/CPHA=0、软件 NSS (SSM=1, SSI=1)、MSB 优先、
 *          禁用 CRC、最低波特率，使能外设。
 */
static int32_t stm32h7_spi_init(struct lt_spi_adapter_s *dev)
{
    struct stm32h7xx_spi_adapter_s *adpt = (struct stm32h7xx_spi_adapter_s *)dev->user_data;
    LL_SPI_InitTypeDef SPI_InitStruct = {0};

    /* 复位并开外设时钟 */
    if (adpt->SPIx == SPI1) {
        LL_APB2_GRP1_ForceReset(LL_APB2_GRP1_PERIPH_SPI1);
        LL_APB2_GRP1_ReleaseReset(LL_APB2_GRP1_PERIPH_SPI1);
        LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SPI1);
    } else if (adpt->SPIx == SPI2) {
        LL_APB1_GRP1_ForceReset(LL_APB1_GRP1_PERIPH_SPI2);
        LL_APB1_GRP1_ReleaseReset(LL_APB1_GRP1_PERIPH_SPI2);
        LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_SPI2);
    } else if (adpt->SPIx == SPI3) {
        LL_APB1_GRP1_ForceReset(LL_APB1_GRP1_PERIPH_SPI3);
        LL_APB1_GRP1_ReleaseReset(LL_APB1_GRP1_PERIPH_SPI3);
        LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_SPI3);
    }

    /* SPI123 内核时钟源（当前使用 PLL1Q） */
    LL_RCC_SetSPIClockSource(LL_RCC_SPI123_CLKSOURCE_PLL1Q);

    /* GPIO 复用 */
    stm32h7_spi_gpio_init(adpt);

    /* 保守基础参数（先通为先） */
    SPI_InitStruct.TransferDirection = LL_SPI_FULL_DUPLEX;
    SPI_InitStruct.Mode              = LL_SPI_MODE_MASTER;
    SPI_InitStruct.DataWidth         = LL_SPI_DATAWIDTH_8BIT;
    SPI_InitStruct.ClockPolarity     = LL_SPI_POLARITY_LOW;
    SPI_InitStruct.ClockPhase        = LL_SPI_PHASE_1EDGE;
    SPI_InitStruct.NSS               = LL_SPI_NSS_SOFT;            /* SSM=1 */
    SPI_InitStruct.BaudRate          = LL_SPI_BAUDRATEPRESCALER_DIV256;
    SPI_InitStruct.BitOrder          = LL_SPI_MSB_FIRST;
    SPI_InitStruct.CRCCalculation    = LL_SPI_CRCCALCULATION_DISABLE;
    SPI_InitStruct.CRCPoly           = 7;

    LL_SPI_Init(adpt->SPIx, &SPI_InitStruct);
    LL_SPI_SetStandard(adpt->SPIx, LL_SPI_PROTOCOL_MOTOROLA);
    LL_SPI_SetFIFOThreshold(adpt->SPIx, LL_SPI_FIFO_TH_01DATA);
    LL_SPI_SetTransferDirection(adpt->SPIx, LL_SPI_FULL_DUPLEX);
    LL_SPI_SetMode(adpt->SPIx, LL_SPI_MODE_MASTER);
    LL_SPI_SetNSSMode(adpt->SPIx, LL_SPI_NSS_SOFT);
    LL_SPI_DisableNSSPulseMgt(adpt->SPIx);

    /* 关键：SSM=1 时必须拉高 SSI */
    SET_BIT(adpt->SPIx->CR1, SPI_CR1_SSI);

    /* 清所有标志，避免挂在 MODF/OVR/EOT 等 */
    adpt->SPIx->IFCR = 0xFFFFFFFFu;

    /* 使能外设 */
    LL_SPI_Enable(adpt->SPIx);

    return 0;
}

/**
 * @brief SPI 运行时配置（波特率、极性、相位、位宽）
 * @param dev SPI 适配器结构体指针
 * @param cfg SPI 配置参数指针
 *
 * @details 根据请求速率动态选择分频系数，支持 CPOL/CPHA/MSB/LSB 配置，
 *          以及 8 位/16 位数据宽度。重新初始化 SPI 时先禁能再配置。
 */
static void stm32h7_spi_configure(struct lt_spi_adapter_s *dev, struct lt_spi_cfg_s *cfg)
{
    struct stm32h7xx_spi_adapter_s *adpt = (struct stm32h7xx_spi_adapter_s *)dev->user_data;
    LL_SPI_InitTypeDef SPI_InitStruct = {0};

    if (cfg->width <= 8)       SPI_InitStruct.DataWidth = LL_SPI_DATAWIDTH_8BIT;
    else if (cfg->width <=16)  SPI_InitStruct.DataWidth = LL_SPI_DATAWIDTH_16BIT;
    else return;

    /* 简化的分频选择（可替换为精确 kernel clk 计算） */
    uint32_t kernel_guess = 48000000UL; /* 建议改为真实 SPI kernel clock */
    uint32_t speed = cfg->speed;
    if (speed > dev->max_speed) speed = dev->max_speed;

    if      (speed >= kernel_guess/2)   SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV2;
    else if (speed >= kernel_guess/4)   SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV4;
    else if (speed >= kernel_guess/8)   SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV8;
    else if (speed >= kernel_guess/16)  SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV16;
    else if (speed >= kernel_guess/32)  SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV32;
    else if (speed >= kernel_guess/64)  SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV64;
    else if (speed >= kernel_guess/128) SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV128;
    else                                SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV256;

    SPI_InitStruct.ClockPolarity  = (cfg->mode & LT_SPI_CPOL) ? LL_SPI_POLARITY_HIGH : LL_SPI_POLARITY_LOW;
    SPI_InitStruct.ClockPhase     = (cfg->mode & LT_SPI_CPHA) ? LL_SPI_PHASE_2EDGE   : LL_SPI_PHASE_1EDGE;
    SPI_InitStruct.BitOrder       = (cfg->mode & LT_SPI_MSB ) ? LL_SPI_MSB_FIRST     : LL_SPI_LSB_FIRST;

    SPI_InitStruct.TransferDirection = LL_SPI_FULL_DUPLEX;
    SPI_InitStruct.Mode              = LL_SPI_MODE_MASTER;
    SPI_InitStruct.NSS               = LL_SPI_NSS_SOFT;
    SPI_InitStruct.CRCCalculation    = LL_SPI_CRCCALCULATION_DISABLE;
    SPI_InitStruct.CRCPoly           = 7;

    LL_SPI_Disable(adpt->SPIx);
    LL_SPI_Init(adpt->SPIx, &SPI_InitStruct);
    LL_SPI_SetStandard(adpt->SPIx, LL_SPI_PROTOCOL_MOTOROLA);
    LL_SPI_SetFIFOThreshold(adpt->SPIx, LL_SPI_FIFO_TH_01DATA);
    LL_SPI_SetTransferDirection(adpt->SPIx, LL_SPI_FULL_DUPLEX);
    LL_SPI_SetMode(adpt->SPIx, LL_SPI_MODE_MASTER);
    LL_SPI_SetNSSMode(adpt->SPIx, LL_SPI_NSS_SOFT);
    LL_SPI_DisableNSSPulseMgt(adpt->SPIx);

    /* 再次保证 SSI=1，清旗，并 Enable */
    SET_BIT(adpt->SPIx->CR1, SPI_CR1_SSI);
    adpt->SPIx->IFCR = 0xFFFFFFFFu;
    LL_SPI_Enable(adpt->SPIx);
    /* CSTART 放到真正传输时触发 */
}

/**
 * @brief SPI 轮询传输（全双工，带超时和错误处理）
 * @param dev SPI 适配器结构体指针
 * @param msg SPI 消息结构体指针
 * @return 成功返回传输字节数，超时返回 -1，错误返回 -2
 *
 * @details 支持 8 位和 16 位数据传输模式。传输前清标志、使能外设、
 *          拉高 SSI、触发 CSTART。逐字节/半字轮询等待 TXP/RXP 标志，
 *          附带超时机制。检测 MODF/OVR/UDR 错误。传输完成后等待 TXC，
 *          清理残留 RXP 标志。
 */
static int32_t stm32h7_spi_transfer(struct lt_spi_adapter_s *dev, struct lt_spi_msg_s *msg)
{
    struct stm32h7xx_spi_adapter_s *adpt = (struct stm32h7xx_spi_adapter_s *)dev->user_data;
    SPI_TypeDef *S = adpt->SPIx;
    uint32_t size = msg->length;

    /* 传输前：清旗 → Enable（若未使能）→ SSI=1 → CSTART */
    S->IFCR = 0xFFFFFFFFu;
    if (!LL_SPI_IsEnabled(S)) LL_SPI_Enable(S);
    SET_BIT(S->CR1, SPI_CR1_SSI);
    LL_SPI_StartMasterTransfer(S);

    if (dev->owner->cfg.width <= 8) {
        const uint8_t *tx = (const uint8_t *)msg->send_buffer;
        uint8_t *rx = (uint8_t *)msg->recv_buffer;

        while (size--) {
            uint8_t data = tx ? *tx++ : 0xFF;

            int to = 200000;
            while (!LL_SPI_IsActiveFlag_TXP(S) && --to) {
                if (LL_SPI_IsActiveFlag_MODF(S) || LL_SPI_IsActiveFlag_OVR(S) || LL_SPI_IsActiveFlag_UDR(S)) goto err_flag;
            }
            if (!to) goto err_timeout;

            LL_SPI_TransmitData8(S, data);

            to = 200000;
            while (!LL_SPI_IsActiveFlag_RXP(S) && --to) {
                if (LL_SPI_IsActiveFlag_MODF(S) || LL_SPI_IsActiveFlag_OVR(S) || LL_SPI_IsActiveFlag_UDR(S)) goto err_flag;
            }
            if (!to) goto err_timeout;

            data = LL_SPI_ReceiveData8(S);
            if (rx) *rx++ = data;
        }
    } else {
        const uint16_t *tx = (const uint16_t *)msg->send_buffer;
        uint16_t *rx = (uint16_t *)msg->recv_buffer;

        while (size--) {
            uint16_t data = tx ? *tx++ : 0xFFFF;

            int to = 200000;
            while (!LL_SPI_IsActiveFlag_TXP(S) && --to) {
                if (LL_SPI_IsActiveFlag_MODF(S) || LL_SPI_IsActiveFlag_OVR(S) || LL_SPI_IsActiveFlag_UDR(S)) goto err_flag;
            }
            if (!to) goto err_timeout;

            LL_SPI_TransmitData16(S, data);

            to = 200000;
            while (!LL_SPI_IsActiveFlag_RXP(S) && --to) {
                if (LL_SPI_IsActiveFlag_MODF(S) || LL_SPI_IsActiveFlag_OVR(S) || LL_SPI_IsActiveFlag_UDR(S)) goto err_flag;
            }
            if (!to) goto err_timeout;

            data = LL_SPI_ReceiveData16(S);
            if (rx) *rx++ = data;
        }
    }

    /* 不等 EOT：仅等 TXC，避免无 TSIZE/无硬件 NSS 时永远不来 */
    {
        int to = 200000;
        while (!LL_SPI_IsActiveFlag_TXC(S) && --to);
        if (!to) goto err_timeout;

        /* 清理可能残留的 RXP，避免下次进入时误判 */
        while (LL_SPI_IsActiveFlag_RXP(S)) (void)LL_SPI_ReceiveData8(S);
    }

    return msg->length;

err_flag:
    S->IFCR = 0xFFFFFFFFu;       /* 清 MODF/OVR/UDR 等 */
    return -2;

err_timeout:
    S->IFCR = 0xFFFFFFFFu;
    return -1;
}

/**
 * @brief 寄存器件 SPI 适配器到 LiteOS SPI 框架
 * @param bus_id        SPI 总线 ID
 * @param adapter       SPI 适配器结构体指针
 * @param adapter_data  硬件 SPI 私有数据指针
 * @return 成功返回 0
 */
int32_t stm32h7xx_spi_register(int32_t bus_id,
                               struct lt_spi_adapter_s *adapter,
                               struct stm32h7xx_spi_adapter_s *adapter_data)
{
    adapter->init       = stm32h7_spi_init;
    adapter->configure  = stm32h7_spi_configure;
    adapter->transfer   = stm32h7_spi_transfer;
    adapter->owner      = NULL;
    adapter->user_data  = adapter_data;
    adapter->max_speed  = adapter_data->max_speed;

    spi_adapter_register(adapter, bus_id);
    return 0;
}
