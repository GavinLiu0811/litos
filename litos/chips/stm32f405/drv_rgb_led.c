/**
 * @file    drv_rgb_led.c
 * @brief   STM32F405 RGB LED 驱动（简单开关控制，非 PWM）
 * @author  Auto-generated
 * @date    2025-05-01
 *
 * 引脚映射:
 * - PC0: RED
 * - PC1: GREEN
 * - PC2: BLUE
 *
 * 颜色控制：
 * - 值 > 127：LED 点亮（引脚拉低）
 * - 值 <= 127：LED 熄灭（引脚拉高）
 *
 * ChangeLog:
 * - 初始版本
 */

#include "device.h"
#include "device_types.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"

/** @brief 当前 RGB 颜色状态 */
struct rgb_color_s rgb_current_color;

/**
 * @brief  RGB LED 设备初始化
 * @param[in] dev  HAL 设备对象指针
 * @retval 0  成功
 */
static int stm32f4xx_rgbled_init(struct hal_dev_s *dev)
{
	return 0;
}

/**
 * @brief  打开 RGB LED 设备，初始化 GPIO 为推挽输出
 * @param[in] dev   HAL 设备对象指针
 * @param[in] flag  打开标志
 * @retval 0  成功
 * @note   初始状态所有 LED 熄灭
 */
static int stm32f4xx_rgbled_open(struct hal_dev_s *dev,uint16_t flag)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Mode       = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Speed      = LL_GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.Pull       = LL_GPIO_PULL_NO;

    GPIO_InitStruct.Pin = LL_GPIO_PIN_0 | LL_GPIO_PIN_1 | LL_GPIO_PIN_2;
    LL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    /* 初始状态：所有引脚拉高（LED 熄灭） */
    LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_13 | LL_GPIO_PIN_14 | LL_GPIO_PIN_15 );

	return 0;
}

/**
 * @brief  读取当前 RGB LED 颜色状态
 * @param[in]  dev    HAL 设备对象指针
 * @param[out] buffer 存放颜色数据的缓冲区
 * @param[in]  size   缓冲区大小
 * @param[in]  pos    读取位置（未使用）
 * @return    size    读取成功
 * @retval -1         缓冲区大小不匹配
 */
static int32_t  stm32f4xx_rgbled_read(struct hal_dev_s *dev, void *buffer, int size,int pos)
{
    struct rgb_color_s *color = buffer;

    if(size == sizeof(struct rgb_color_s)){
        *color = rgb_current_color;
        return size;
    }

	return -1;
}

/**
 * @brief  设置 RGB LED 颜色
 * @param[in] dev    HAL 设备对象指针
 * @param[in] buffer 包含 rgb_color_s 结构的数据
 * @param[in] size   数据大小
 * @param[in] pos    写入位置（未使用）
 * @return    size   写入成功
 * @retval -1        参数错误
 * @note    值 > 127 点亮对应颜色通道，<= 127 熄灭
 */
static int32_t  stm32f4xx_rgbled_write(struct hal_dev_s *dev, void *buffer, int size,int pos)
{
    struct rgb_color_s *color = buffer;

    if(size == sizeof(struct rgb_color_s)){
        rgb_current_color = *color;

        if(rgb_current_color.red > 127){
            LL_GPIO_ResetOutputPin(GPIOC,LL_GPIO_PIN_0);
        }else{
            LL_GPIO_SetOutputPin(GPIOC,LL_GPIO_PIN_0);
        }

        if(rgb_current_color.green > 127){
            LL_GPIO_ResetOutputPin(GPIOC,LL_GPIO_PIN_1);
        }else{
            LL_GPIO_SetOutputPin(GPIOC,LL_GPIO_PIN_1);
        }

        if(rgb_current_color.blue > 127){
            LL_GPIO_ResetOutputPin(GPIOC,LL_GPIO_PIN_2);
        }else{
            LL_GPIO_SetOutputPin(GPIOC,LL_GPIO_PIN_2);
        }

        return size;
    }

	return -1;
}

/** @brief RGB LED 设备实例 */
struct lt_dev_s stm32f4xx_rgbled_dev;

/**
 * @brief  注册 RGB LED 设备到 LiteOS 设备框架
 * @retval 0  注册成功
 */
int stm32f4xx_rgbled_register(void)
{
	stm32f4xx_rgbled_dev.init  = stm32f4xx_rgbled_init;
    stm32f4xx_rgbled_dev.open  = stm32f4xx_rgbled_open;
	stm32f4xx_rgbled_dev.read  = stm32f4xx_rgbled_read;
	stm32f4xx_rgbled_dev.write = stm32f4xx_rgbled_write;

	lt_dev_register(&stm32f4xx_rgbled_dev,"rgbled",O_RDWR);
	return 0;
}
