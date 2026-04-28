/**
 * STM32F4 Software I2C Implementation (rewritten)
 *
 * Key changes:
 * - SDA/SCL are configured once as open-drain outputs
 * - No dynamic GPIO mode switching during I2C transaction
 * - To send '1' or read ACK/data, master releases SDA by writing HIGH
 * - To send '0', master drives SDA LOW
 *
 * Notes:
 * - External pull-up resistors are required (you said you already have them)
 * - No clock stretching support
 * - No multi-master arbitration
 * - Speed still depends on software delay calibration
 */

#include "stm32f4xx_ll_rcc.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_gpio.h"
#include "drv_i2c.h"
#include "litos.h"
#include "lsh_cmd.h"

static void siic_delay_us(volatile uint32_t us)
{
    while (us--) {
        __NOP();
    }
}

/* GPIO helpers */
static inline void stm32f4xx_set_gpio(volatile struct stm32f4xx_gpio_s *gpio)
{
    /* Open-drain output HIGH = release line */
    LL_GPIO_SetOutputPin(gpio->port, gpio->pin);
}

static inline void stm32f4xx_reset_gpio(volatile struct stm32f4xx_gpio_s *gpio)
{
    /* Open-drain output LOW = actively pull line low */
    LL_GPIO_ResetOutputPin(gpio->port, gpio->pin);
}

static inline uint8_t stm32f4xx_read_gpio(volatile struct stm32f4xx_gpio_s *gpio)
{
    return LL_GPIO_IsInputPinSet(gpio->port, gpio->pin) ? 1 : 0;
}

/* Keep these names if other code references them, but no dynamic re-init anymore */
void stm32f4xx_set_gpio_out(struct stm32f4xx_gpio_s *gpio)
{
    (void)gpio;
}

void stm32f4xx_set_gpio_in(struct stm32f4xx_gpio_s *gpio)
{
    (void)gpio;
}

/* Macros for readability */
#define IIC_SDA_HIGH(adpt)   stm32f4xx_set_gpio((adpt)->sda)
#define IIC_SDA_LOW(adpt)    stm32f4xx_reset_gpio((adpt)->sda)
#define IIC_SCL_HIGH(adpt)   stm32f4xx_set_gpio((adpt)->scl)
#define IIC_SCL_LOW(adpt)    stm32f4xx_reset_gpio((adpt)->scl)
#define IIC_READ_SDA(adpt)   stm32f4xx_read_gpio((adpt)->sda)
#define IIC_DELAY(adpt)      siic_delay_us((adpt)->delay_num)

/* START condition: SDA high->low while SCL high */
void IIC_Start(struct stm32f4xx_i2c_adapter *adpt)
{
    IIC_SDA_HIGH(adpt);
    IIC_SCL_HIGH(adpt);
    IIC_DELAY(adpt);

    IIC_SDA_LOW(adpt);
    IIC_DELAY(adpt);

    IIC_SCL_LOW(adpt);
    IIC_DELAY(adpt);
}

/* STOP condition: SDA low->high while SCL high */
void IIC_Stop(struct stm32f4xx_i2c_adapter *adpt)
{
    IIC_SCL_LOW(adpt);
    IIC_SDA_LOW(adpt);
    IIC_DELAY(adpt);

    IIC_SCL_HIGH(adpt);
    IIC_DELAY(adpt);

    IIC_SDA_HIGH(adpt);
    IIC_DELAY(adpt);
}

/* Repeated START condition */
void IIC_Repeated_Start(struct stm32f4xx_i2c_adapter *adpt)
{
    IIC_SDA_HIGH(adpt);
    IIC_DELAY(adpt);

    IIC_SCL_HIGH(adpt);
    IIC_DELAY(adpt);

    IIC_SDA_LOW(adpt);
    IIC_DELAY(adpt);

    IIC_SCL_LOW(adpt);
    IIC_DELAY(adpt);
}

/* Bus recovery: toggle SCL 9 times while SDA released */
void IIC_Bus_Recovery(struct stm32f4xx_i2c_adapter *adpt)
{
    uint8_t i;

    IIC_SDA_HIGH(adpt);
    IIC_DELAY(adpt);

    for (i = 0; i < 9; i++) {
        IIC_SCL_LOW(adpt);
        IIC_DELAY(adpt);
        IIC_SCL_HIGH(adpt);
        IIC_DELAY(adpt);
    }

    IIC_Stop(adpt);
}

/* Wait for slave ACK.
 * Master releases SDA, then raises SCL and samples SDA.
 * ACK = SDA pulled low by slave
 */
uint8_t IIC_Wait_Ack(struct stm32f4xx_i2c_adapter *adpt)
{
    uint32_t timeout = 0;

    IIC_SCL_LOW(adpt);
    IIC_SDA_HIGH(adpt);   /* release SDA */
    IIC_DELAY(adpt);

    IIC_SCL_HIGH(adpt);
    IIC_DELAY(adpt);

    while (IIC_READ_SDA(adpt)) {
        timeout++;
        if (timeout > 10000U) {
            IIC_Stop(adpt);
            return 1;   /* no ACK */
        }
    }

    IIC_SCL_LOW(adpt);
    IIC_DELAY(adpt);
    return 0;
}

/* Send ACK bit */
void IIC_Ack(struct stm32f4xx_i2c_adapter *adpt)
{
    IIC_SCL_LOW(adpt);
    IIC_SDA_LOW(adpt);    /* ACK = drive SDA low */
    IIC_DELAY(adpt);

    IIC_SCL_HIGH(adpt);
    IIC_DELAY(adpt);

    IIC_SCL_LOW(adpt);
    IIC_DELAY(adpt);

    IIC_SDA_HIGH(adpt);   /* release SDA */
    IIC_DELAY(adpt);
}

/* Send NACK bit */
void IIC_NAck(struct stm32f4xx_i2c_adapter *adpt)
{
    IIC_SCL_LOW(adpt);
    IIC_SDA_HIGH(adpt);   /* NACK = release SDA */
    IIC_DELAY(adpt);

    IIC_SCL_HIGH(adpt);
    IIC_DELAY(adpt);

    IIC_SCL_LOW(adpt);
    IIC_DELAY(adpt);
}

/* Send one byte, MSB first */
void IIC_Send_Byte(struct stm32f4xx_i2c_adapter *adpt, uint8_t txd)
{
    uint8_t t;

    IIC_SCL_LOW(adpt);
    IIC_DELAY(adpt);

    for (t = 0; t < 8; t++) {
        if (txd & 0x80U) {
            IIC_SDA_HIGH(adpt);   /* send '1' by releasing SDA */
        } else {
            IIC_SDA_LOW(adpt);    /* send '0' by pulling SDA low */
        }

        txd <<= 1;
        IIC_DELAY(adpt);

        IIC_SCL_HIGH(adpt);
        IIC_DELAY(adpt);

        IIC_SCL_LOW(adpt);
        IIC_DELAY(adpt);
    }

    /* release SDA after byte, ready for ACK */
    IIC_SDA_HIGH(adpt);
    IIC_DELAY(adpt);
}

/* Read one byte from slave.
 * ack = 1 -> send ACK after byte
 * ack = 0 -> send NACK after byte
 */
uint8_t IIC_Read_Byte(struct stm32f4xx_i2c_adapter *adpt, unsigned char ack)
{
    uint8_t i;
    uint8_t receive = 0;

    IIC_SDA_HIGH(adpt);   /* release SDA so slave can drive it */

    for (i = 0; i < 8; i++) {
        receive <<= 1;

        IIC_SCL_LOW(adpt);
        IIC_DELAY(adpt);

        IIC_SCL_HIGH(adpt);
        IIC_DELAY(adpt);

        if (IIC_READ_SDA(adpt)) {
            receive |= 0x01U;
        }
    }

    IIC_SCL_LOW(adpt);
    IIC_DELAY(adpt);

    if (ack) {
        IIC_Ack(adpt);
    } else {
        IIC_NAck(adpt);
    }

    return receive;
}

int stm32f4xx_soft_i2c_adapter_init(struct lt_i2c_adapter_s *hal_adpt)
{
    struct stm32f4xx_i2c_adapter *adpt =
        (struct stm32f4xx_i2c_adapter *)hal_adpt->user_data;

    LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

    LL_AHB1_GRP1_EnableClock(adpt->scl->clock | adpt->sda->clock);

    GPIO_InitStruct.Mode       = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Speed      = LL_GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;
    GPIO_InitStruct.Pull       = LL_GPIO_PULL_NO;   /* external pull-ups present */

    GPIO_InitStruct.Pin        = adpt->scl->pin;
    LL_GPIO_Init(adpt->scl->port, &GPIO_InitStruct);

    GPIO_InitStruct.Pin        = adpt->sda->pin;
    LL_GPIO_Init(adpt->sda->port, &GPIO_InitStruct);

    /* release both lines */
    IIC_SCL_HIGH(adpt);
    IIC_SDA_HIGH(adpt);

    lsh_printf("iic init\r\n");
    return 0;
}

int stm32f4xx_soft_i2c_adapter_configure(struct lt_i2c_adapter_s *adpt,
                                         struct lt_i2c_cfg_s *cfg)
{
    struct stm32f4xx_i2c_adapter *stm_adpt =
        (struct stm32f4xx_i2c_adapter *)adpt->user_data;

    if (cfg->speed > 10) {
        stm_adpt->delay_num = 1000000U / cfg->speed;
    } else {
        stm_adpt->delay_num = 100000U;
    }

    if (stm_adpt->delay_num < 1U) {
        stm_adpt->delay_num = 1U;
    }

    if (stm_adpt->delay_num > 100000U) {
        stm_adpt->delay_num = 100000U;
    }

    return 0;
}

int stm32f4xx_soft_i2c_adapter_transfer(struct lt_i2c_adapter_s *hal_adpt,
                                        struct lt_i2c_msg_s *msg,
                                        int num)
{
    int i, j;
    struct stm32f4xx_i2c_adapter *adpt =
        (struct stm32f4xx_i2c_adapter *)hal_adpt->user_data;
    int retry_count = 0;
    const int max_retries = 3;

retry_transaction:
    if (retry_count >= max_retries) {
        return -1;
    }

    if (retry_count > 0) {
        IIC_Bus_Recovery(adpt);
        lt_msleep(1);
    }

    retry_count++;

    lt_thread_suspend_all();

    for (i = 0; i < num; i++) {
        if (i == 0) {
            IIC_Start(adpt);
        } else if (msg[i].flags & LT_I2C_REPEATED_START) {
            IIC_Repeated_Start(adpt);
        } else {
            IIC_Stop(adpt);
            IIC_Start(adpt);
        }

        if (msg[i].flags & LT_I2C_RD) {
            IIC_Send_Byte(adpt, (uint8_t)((msg[i].addr << 1) | 0x01U));
            if (IIC_Wait_Ack(adpt)) {
                IIC_Stop(adpt);
                lt_thread_resume_all();
                goto retry_transaction;
            }

            for (j = 0; j < msg[i].length; j++) {
                if (j == (msg[i].length - 1)) {
                    msg[i].buff[j] = IIC_Read_Byte(adpt, 0);  /* last byte -> NACK */
                } else {
                    msg[i].buff[j] = IIC_Read_Byte(adpt, 1);  /* more bytes -> ACK */
                }
            }
        } else {
            IIC_Send_Byte(adpt, (uint8_t)(msg[i].addr << 1));
            if (IIC_Wait_Ack(adpt)) {
                IIC_Stop(adpt);
                lt_thread_resume_all();
                goto retry_transaction;
            }

            for (j = 0; j < msg[i].length; j++) {
                IIC_Send_Byte(adpt, msg[i].buff[j]);
                if (IIC_Wait_Ack(adpt)) {
                    IIC_Stop(adpt);
                    lt_thread_resume_all();
                    goto retry_transaction;
                }
            }
        }

        if (i == (num - 1)) {
            IIC_Stop(adpt);
        }
    }

    lt_thread_resume_all();
    return num;
}

int stm32f4xx_i2c_register(int bus_id,
                           struct lt_i2c_adapter_s *adapter,
                           struct stm32f4xx_i2c_adapter *i2c)
{
    i2c->delay_num = 1;

    adapter->init      = stm32f4xx_soft_i2c_adapter_init;
    adapter->configure = stm32f4xx_soft_i2c_adapter_configure;
    adapter->transfer  = stm32f4xx_soft_i2c_adapter_transfer;
    adapter->user_data = i2c;

    i2c_adapter_register(adapter, bus_id);

    return 0;
}