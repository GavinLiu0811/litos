/**
 * @file    drv_i2c.c
 * @brief   STM32F405 软件 I2C (Bit-bang) 驱动实现
 * @author  Auto-generated
 * @date    2025-05-01
 *
 * 关键设计：
 * - SDA/SCL 配置为开漏输出（open-drain），无需在 I2C 传输过程中动态切换 GPIO 模式
 * - 发送 '1' 或等待 ACK 时，主机释放 SDA（写高）
 * - 发送 '0' 时，主机拉低 SDA
 * - 需要外部上拉电阻
 *
 * ChangeLog:
 * - 初始版本
 */

#include "stm32f4xx_ll_rcc.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_gpio.h"
#include "drv_i2c.h"
#include "litos.h"
#include "lsh_cmd.h"

/**
 * @brief  软件 I2C 微秒级延时
 * @param[in] us  延时微秒数
 * @note   通过 NOP 空指令循环实现，精度依赖于 CPU 主频
 */
static void siic_delay_us(volatile uint32_t us)
{
    while (us--) {
        __NOP();
    }
}

/**
 * @brief  GPIO 输出高电平（释放开漏线）
 * @param[in] gpio  GPIO 描述结构指针
 */
static inline void stm32f4xx_set_gpio(volatile struct stm32f4xx_gpio_s *gpio)
{
    /* 开漏输出 HIGH = 释放线路 */
    LL_GPIO_SetOutputPin(gpio->port, gpio->pin);
}

/**
 * @brief  GPIO 输出低电平（主动拉低开漏线）
 * @param[in] gpio  GPIO 描述结构指针
 */
static inline void stm32f4xx_reset_gpio(volatile struct stm32f4xx_gpio_s *gpio)
{
    /* 开漏输出 LOW = 主动拉低线路 */
    LL_GPIO_ResetOutputPin(gpio->port, gpio->pin);
}

/**
 * @brief  读取 GPIO 引脚输入电平
 * @param[in] gpio   GPIO 描述结构指针
 * @retval 1  引脚为高电平
 * @retval 0  引脚为低电平
 */
static inline uint8_t stm32f4xx_read_gpio(volatile struct stm32f4xx_gpio_s *gpio)
{
    return LL_GPIO_IsInputPinSet(gpio->port, gpio->pin) ? 1 : 0;
}

/**
 * @brief  空函数，兼容旧代码接口（不再需要动态模式切换）
 * @param[in] gpio  未使用
 */
void stm32f4xx_set_gpio_out(struct stm32f4xx_gpio_s *gpio)
{
    (void)gpio;
}

/**
 * @brief  空函数，兼容旧代码接口（不再需要动态模式切换）
 * @param[in] gpio  未使用
 */
void stm32f4xx_set_gpio_in(struct stm32f4xx_gpio_s *gpio)
{
    (void)gpio;
}

/* 宏定义以提高代码可读性 */
/** @brief 设置 SDA 为高电平 */
#define IIC_SDA_HIGH(adpt)   stm32f4xx_set_gpio((adpt)->sda)
/** @brief 设置 SDA 为低电平 */
#define IIC_SDA_LOW(adpt)    stm32f4xx_reset_gpio((adpt)->sda)
/** @brief 设置 SCL 为高电平 */
#define IIC_SCL_HIGH(adpt)   stm32f4xx_set_gpio((adpt)->scl)
/** @brief 设置 SCL 为低电平 */
#define IIC_SCL_LOW(adpt)    stm32f4xx_reset_gpio((adpt)->scl)
/** @brief 读取 SDA 电平 */
#define IIC_READ_SDA(adpt)   stm32f4xx_read_gpio((adpt)->sda)
/** @brief 微秒延时 */
#define IIC_DELAY(adpt)      siic_delay_us((adpt)->delay_num)

/**
 * @brief  I2C 起始条件：SCL 高电平时 SDA 由高变低
 * @param[in] adpt  I2C 适配器指针
 */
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

/**
 * @brief  I2C 停止条件：SCL 高电平时 SDA 由低变高
 * @param[in] adpt  I2C 适配器指针
 */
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

/**
 * @brief  I2C 重复起始条件
 * @param[in] adpt  I2C 适配器指针
 */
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

/**
 * @brief  I2C 总线恢复：释放 SDA，时钟 SCL 9 次
 * @param[in] adpt  I2C 适配器指针
 */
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

/**
 * @brief  等待从机 ACK 应答
 * @param[in] adpt  I2C 适配器指针
 * @retval 0  收到 ACK（从机拉低 SDA）
 * @retval 1  超时未收到 ACK（自动发送停止条件）
 */
uint8_t IIC_Wait_Ack(struct stm32f4xx_i2c_adapter *adpt)
{
    uint32_t timeout = 0;

    IIC_SCL_LOW(adpt);
    IIC_SDA_HIGH(adpt);   /* 释放 SDA */
    IIC_DELAY(adpt);

    IIC_SCL_HIGH(adpt);
    IIC_DELAY(adpt);

    while (IIC_READ_SDA(adpt)) {
        timeout++;
        if (timeout > 10000U) {
            IIC_Stop(adpt);
            return 1;   /* 无 ACK */
        }
    }

    IIC_SCL_LOW(adpt);
    IIC_DELAY(adpt);
    return 0;
}

/**
 * @brief  发送 ACK 应答位
 * @param[in] adpt  I2C 适配器指针
 */
void IIC_Ack(struct stm32f4xx_i2c_adapter *adpt)
{
    IIC_SCL_LOW(adpt);
    IIC_SDA_LOW(adpt);    /* ACK = 拉低 SDA */
    IIC_DELAY(adpt);

    IIC_SCL_HIGH(adpt);
    IIC_DELAY(adpt);

    IIC_SCL_LOW(adpt);
    IIC_DELAY(adpt);

    IIC_SDA_HIGH(adpt);   /* 释放 SDA */
    IIC_DELAY(adpt);
}

/**
 * @brief  发送 NACK 应答位
 * @param[in] adpt  I2C 适配器指针
 */
void IIC_NAck(struct stm32f4xx_i2c_adapter *adpt)
{
    IIC_SCL_LOW(adpt);
    IIC_SDA_HIGH(adpt);   /* NACK = 释放 SDA */
    IIC_DELAY(adpt);

    IIC_SCL_HIGH(adpt);
    IIC_DELAY(adpt);

    IIC_SCL_LOW(adpt);
    IIC_DELAY(adpt);
}

/**
 * @brief  发送一个字节数据（MSB 在先）
 * @param[in] adpt  I2C 适配器指针
 * @param[in] txd   待发送的字节
 */
void IIC_Send_Byte(struct stm32f4xx_i2c_adapter *adpt, uint8_t txd)
{
    uint8_t t;

    IIC_SCL_LOW(adpt);
    IIC_DELAY(adpt);

    for (t = 0; t < 8; t++) {
        if (txd & 0x80U) {
            IIC_SDA_HIGH(adpt);   /* 发送 '1'：释放 SDA */
        } else {
            IIC_SDA_LOW(adpt);    /* 发送 '0'：拉低 SDA */
        }

        txd <<= 1;
        IIC_DELAY(adpt);

        IIC_SCL_HIGH(adpt);
        IIC_DELAY(adpt);

        IIC_SCL_LOW(adpt);
        IIC_DELAY(adpt);
    }

    /* 字节发送完成后释放 SDA，准备接收 ACK */
    IIC_SDA_HIGH(adpt);
    IIC_DELAY(adpt);
}

/**
 * @brief  读取一个字节数据
 * @param[in]  adpt  I2C 适配器指针
 * @param[in]  ack   应答标志：1=发送 ACK，0=发送 NACK
 * @return   接收到的字节
 */
uint8_t IIC_Read_Byte(struct stm32f4xx_i2c_adapter *adpt, unsigned char ack)
{
    uint8_t i;
    uint8_t receive = 0;

    IIC_SDA_HIGH(adpt);   /* 释放 SDA，允许从机驱动 */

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

/**
 * @brief  初始化软件 I2C 适配器（配置 GPIO 为开漏输出）
 * @param[in] hal_adpt  LiteOS I2C 适配器指针
 * @retval 0  成功
 */
int stm32f4xx_soft_i2c_adapter_init(struct lt_i2c_adapter_s *hal_adpt)
{
    struct stm32f4xx_i2c_adapter *adpt =
        (struct stm32f4xx_i2c_adapter *)hal_adpt->user_data;

    LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

    LL_AHB1_GRP1_EnableClock(adpt->scl->clock | adpt->sda->clock);

    GPIO_InitStruct.Mode       = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Speed      = LL_GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;
    GPIO_InitStruct.Pull       = LL_GPIO_PULL_NO;   /* 外部上拉 */

    GPIO_InitStruct.Pin        = adpt->scl->pin;
    LL_GPIO_Init(adpt->scl->port, &GPIO_InitStruct);

    GPIO_InitStruct.Pin        = adpt->sda->pin;
    LL_GPIO_Init(adpt->sda->port, &GPIO_InitStruct);

    /* 释放两条线 */
    IIC_SCL_HIGH(adpt);
    IIC_SDA_HIGH(adpt);

    lsh_printf("iic init\r\n");
    return 0;
}

/**
 * @brief  配置软件 I2C 速率
 * @param[in] hal_adpt  LiteOS I2C 适配器指针
 * @param[in] cfg       I2C 配置参数（包含速率）
 * @retval 0  成功
 */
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

/**
 * @brief  执行 I2C 数据传输（支持多消息、读写组合）
 * @param[in] hal_adpt  LiteOS I2C 适配器指针
 * @param[in] msg       I2C 消息数组
 * @param[in] num       消息数量
 * @return   num        传输成功
 * @return   -1         重试超时失败
 * @note    支持自动重试（总线恢复）最多 3 次
 */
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
                    msg[i].buff[j] = IIC_Read_Byte(adpt, 0);  /* 最后字节 -> NACK */
                } else {
                    msg[i].buff[j] = IIC_Read_Byte(adpt, 1);  /* 更多数据 -> ACK */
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

/**
 * @brief  注册软件 I2C 适配器到 LiteOS I2C 框架
 * @param[in] bus_id   总线编号
 * @param[in] adapter  LiteOS I2C 适配器实例
 * @param[in] i2c      STM32 软件 I2C 私有数据结构
 * @retval 0  注册成功
 */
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
