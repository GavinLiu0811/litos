#include "spi.h"
#include "stm32f4xx_ll_rcc.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_spi.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_gpio.h"
#include "drv_spi_stm32f4xx.h"


static void  stm32f4_spi_gpio_init(struct stm32f4xx_spi_adapter_s *dev)
{
    LL_GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    LL_AHB1_GRP1_EnableClock(dev->miso->clock);
    LL_AHB1_GRP1_EnableClock(dev->mosi->clock);
    LL_AHB1_GRP1_EnableClock(dev->sck->clock);

    GPIO_InitStruct.Pin = dev->sck->pin;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Alternate = dev->sck->alternate;
    LL_GPIO_Init(dev->sck->port, &GPIO_InitStruct);
    
    GPIO_InitStruct.Pin = dev->miso->pin;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Alternate = dev->miso->alternate;
    LL_GPIO_Init(dev->miso->port, &GPIO_InitStruct);
    
    GPIO_InitStruct.Pin = dev->mosi->pin;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    GPIO_InitStruct.Alternate = dev->mosi->alternate;
    LL_GPIO_Init(dev->mosi->port, &GPIO_InitStruct);
	
	
	LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
	LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOB);
	LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOC);

	GPIO_InitStruct.Pin = LL_GPIO_PIN_0 | LL_GPIO_PIN_1;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	LL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	
	GPIO_InitStruct.Pin = LL_GPIO_PIN_1 |LL_GPIO_PIN_10;
	LL_GPIO_Init(GPIOD, &GPIO_InitStruct);
	
}

static void stm32f4_spi_cs_take(int id)
{
	if(id == 1){
		LL_GPIO_ResetOutputPin(GPIOB, LL_GPIO_PIN_1);
	}
	
	if(id == 2){
		LL_GPIO_ResetOutputPin(GPIOB, LL_GPIO_PIN_0);
	}
	
	if(id == 3){
		LL_GPIO_ResetOutputPin(GPIOD, LL_GPIO_PIN_1);
	}
    
    if(id == 4){
		LL_GPIO_ResetOutputPin(GPIOD, LL_GPIO_PIN_10);
	}
    
    if(id == 5){
        LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_10);
    }


}

static void stm32f4_spi_cs_release(int id)
{
	if(id == 1){
		LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_1);
	}
	
	if(id == 2){
		LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_0);
	}
	
	if(id == 3){
		LL_GPIO_SetOutputPin(GPIOD, LL_GPIO_PIN_1);
	}
    
    if(id == 4){
		LL_GPIO_SetOutputPin(GPIOD, LL_GPIO_PIN_10);
	}
    
    if(id == 5){
        LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_10);
    }
}	

static int  stm32f4_spi_init(struct lt_spi_adapter_s *dev)
{
	struct stm32f4xx_spi_adapter_s *adpt = (struct stm32f4xx_spi_adapter_s *)dev->user_data;
    LL_SPI_InitTypeDef SPI_InitStruct = {0};
	
	if(adpt->enable_clock != NULL){
		adpt->enable_clock(adpt->clock);
	}else{
		return -1;
	}
        
	stm32f4_spi_gpio_init(adpt);

    SPI_InitStruct.TransferDirection = LL_SPI_FULL_DUPLEX;
    SPI_InitStruct.Mode = LL_SPI_MODE_MASTER;
    SPI_InitStruct.DataWidth = LL_SPI_DATAWIDTH_8BIT;
    SPI_InitStruct.ClockPolarity = LL_SPI_POLARITY_LOW;
    SPI_InitStruct.ClockPhase = LL_SPI_PHASE_1EDGE;
    SPI_InitStruct.NSS = LL_SPI_NSS_SOFT;
    SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV2;
    SPI_InitStruct.BitOrder = LL_SPI_MSB_FIRST;
    SPI_InitStruct.CRCCalculation = LL_SPI_CRCCALCULATION_DISABLE;
    SPI_InitStruct.CRCPoly = 10;
    LL_SPI_Init(adpt->SPIx, &SPI_InitStruct);
    LL_SPI_SetStandard(adpt->SPIx, LL_SPI_PROTOCOL_MOTOROLA);

	return 0;
}


static void stm32f4_spi_configure(struct lt_spi_adapter_s *dev,
                          struct lt_spi_cfg_s *cfg)
{
    struct stm32f4xx_spi_adapter_s *adpt = (struct stm32f4xx_spi_adapter_s *)dev->user_data;
	uint32_t stm32_apb_clock;
    LL_SPI_InitTypeDef SPI_InitStruct = {0};

    /* data_width */
    if(cfg->width <= 8){
        SPI_InitStruct.DataWidth = LL_SPI_DATAWIDTH_8BIT;
    }else if(cfg->width <= 16){
        SPI_InitStruct.DataWidth = LL_SPI_DATAWIDTH_16BIT;
    }else{
        return;
    }

	if(adpt->SPIx == SPI1){
		stm32_apb_clock = 84000000; 
	}else{
		stm32_apb_clock = 42000000;
	}		
	
	uint32_t speed = cfg->speed; 

	if(speed > dev->max_speed){
		speed = dev->max_speed;
	}

	if(speed >= stm32_apb_clock/2){
		SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV2;
	}else if(speed >= stm32_apb_clock/4){
		SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV4;
	}else if(speed >= stm32_apb_clock/8){
		SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV8;
	}else if(speed >= stm32_apb_clock/16){
		SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV16;
	}else if(speed >= stm32_apb_clock/32){
		SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV32;
	}else if(speed >= stm32_apb_clock/64){
		SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV64;
	}else if(speed >= stm32_apb_clock/128){
		SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV128;
	}else{
		SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV256;
	}

    /* CPOL */
    if(cfg->mode & LT_SPI_CPOL){
        SPI_InitStruct.ClockPolarity = LL_SPI_POLARITY_HIGH;
    }else{
        SPI_InitStruct.ClockPolarity = LL_SPI_POLARITY_LOW;
    }
    /* CPHA */
    if(cfg->mode & LT_SPI_CPHA){
        SPI_InitStruct.ClockPhase = LL_SPI_PHASE_2EDGE;
    }else{
        SPI_InitStruct.ClockPhase = LL_SPI_PHASE_1EDGE;
    }
    /* MSB or LSB */
    if(cfg->mode & LT_SPI_MSB){
        SPI_InitStruct.BitOrder = LL_SPI_MSB_FIRST;
    }else{
        SPI_InitStruct.BitOrder = LL_SPI_LSB_FIRST;
    }
    
    SPI_InitStruct.TransferDirection = LL_SPI_FULL_DUPLEX;
    SPI_InitStruct.Mode = LL_SPI_MODE_MASTER;
    SPI_InitStruct.NSS = LL_SPI_NSS_SOFT;

    SPI_InitStruct.CRCCalculation = LL_SPI_CRCCALCULATION_DISABLE;
    SPI_InitStruct.CRCPoly = 10;
    LL_SPI_Init(adpt->SPIx, &SPI_InitStruct);
    LL_SPI_SetStandard(adpt->SPIx, LL_SPI_PROTOCOL_MOTOROLA);
    LL_SPI_Enable(adpt->SPIx);
}

static int stm32f4_spi_transfer(struct lt_spi_adapter_s *dev, struct lt_spi_msg_s* message)
{
   struct stm32f4xx_spi_adapter_s *adpt = (struct stm32f4xx_spi_adapter_s *)dev->user_data;

    SPI_TypeDef *SPIx = adpt->SPIx;
    uint32_t size = message->length;
	
    {
        if(dev->owner->cfg.width <= 8)
        {
            const uint8_t * send_ptr = message->send_buffer;
            uint8_t * recv_ptr = message->recv_buffer;

            while(size--)
            {
                uint8_t data = 0xFF;

                if(send_ptr != NULL)
                {
                    data = *send_ptr++;
                }
                
                while((SPIx->SR & LL_SPI_SR_TXE) == 0); 
                SPIx->DR = data; 
                
                while((SPIx->SR & LL_SPI_SR_RXNE) == 0);
                data = SPIx->DR;
                

                if(recv_ptr != NULL)
                {
                    *recv_ptr++ = data;
                }
            }
        }
        else if(dev->owner->cfg.width <= 16)
        {
            const uint16_t * send_ptr = (const uint16_t*)message->send_buffer;
            uint16_t * recv_ptr = (uint16_t*)message->recv_buffer;

            while(size--)
            {
                uint16_t data = 0xFF;

                if(send_ptr != NULL)
                {
                    data = *send_ptr++;
                }

                while((SPI1->SR & LL_SPI_SR_TXE) == 0); 
                SPI1->DR = data; 
                
                while((SPI1->SR & LL_SPI_SR_RXNE) == 0);
                data = SPI1->DR;

                if(recv_ptr != NULL)
                {
                    *recv_ptr++ = data;
                }
            }
        }
    }

    return message->length;
};

int stm32f4xx_spi_register(int bus_id,struct lt_spi_adapter_s *adapter,struct stm32f4xx_spi_adapter_s *adapter_data)
{
	adapter->init 		= stm32f4_spi_init;
	adapter->configure 	= stm32f4_spi_configure;
	adapter->transfer  	= stm32f4_spi_transfer;
	adapter->cs_take    = stm32f4_spi_cs_take;
	adapter->cs_release = stm32f4_spi_cs_release;
	adapter->owner      = NULL;
	adapter->user_data  = adapter_data;
	adapter->max_speed  = adapter_data->max_speed;
	
	spi_adapter_register(adapter,bus_id);
	
	return 0;
};


