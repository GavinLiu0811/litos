/**
 * @file w25qxx.h
 * @brief W25QXX SPI Flash 存储器驱动头文件
 * @author aozima (original RT-Thread), adapted for litos
 * @date 2011
 *
 * ChangeLog:
 * - 2011-12-16  aozima  the first version (RT-Thread)
 * - 2012-08-23  aozima  add flash lock
 *
 * W25QXX SPI Flash 设备注册接口和引脚宏定义。
 */

#ifndef _LITOS_W25QXX_H_
#define _LITOS_W25QXX_H_

#include "stm32f4xx.h"  // cppcheck-suppress misra-c2012-21.1

#include <litos.h>

/* HW register and pin macros (STM32 HAL constants, cannot be enum) */
// cppcheck-suppress misra-c2012-2.5
#define FLASH_CS_PORT                GPIOB
// cppcheck-suppress misra-c2012-2.5
#define FLASH_CS_CLK                 RCC_AHB1Periph_GPIOB
// cppcheck-suppress misra-c2012-2.5
#define FLASH_CS_PIN                 GPIO_Pin_12

/**
 * @brief W25QXX Flash 设备结构体
 *
 * 包含块设备几何信息和互斥锁。
 */
struct w25qxx_dev_s
{
    struct lt_dev_block_geometry_s geometry; /**< 块设备几何信息（扇区大小/数量/块大小） */
    mutex_t            lock; /**< 互斥锁，用于多线程访问保护 */
};

/**
 * @brief 初始化并注册 W25QXX SPI Flash 设备
 * @return spi_device_register 的返回值
 */
int w25qxx_init(void);

#endif
