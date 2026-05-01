/**
 * @file    board.h
 * @brief   RidingCamera4 板级配置头文件 (STM32F405)
 * @author  litos 团队
 * @date    2024
 *
 * @par ChangeLog:
 * - 初始版本：定义 RideCamera V4 的外设映射和 GPIO 引脚配置
 *
 * @note RidingCamera V4 主要用于相机云台控制，包含快门/对焦/闪光灯/
 *       风扇/电源开关等 GPIO 控制引脚定义。
 *       外设路径采用 /dev/ 前缀格式。
 */

#ifndef _BOARD_H_
#define _BOARD_H_

/*========================== 板级标识 ==========================*/

/** @brief PILink 板级 ID */
#define  PILINK_BOARD_ID   0x02

/*========================== 外设设备映射 ==========================*/

/** @brief PILink 主链路设备路径 */
#define  PILINK_DEVICE    "/dev/ttyS6"
/** @brief PILink 备用链路设备路径 */
#define  PILINK2_DEVICE   "/dev/ttyS1"
/** @brief SBUS 接收机设备路径 */
#define  SBUS_DEVICE      "/dev/ttyS5"
/** @brief 控制台 Shell 设备路径（虚拟串口） */
#define  SHELL_DEVICE     "/dev/ttyP1"
/** @brief GPS 设备路径 */
#define  GPS_DEVICE       "/dev/ttyS4"

#ifdef __cplusplus
extern "C" {
#endif

/*========================== 相机控制 GPIO 引脚 ==========================*/

/** @brief 快门控制引脚端口：GPIOA */
#define BOARD_PIN_SHTTER_PORT    GPIO_PORT_A
/** @brief 快门控制引脚号：Pin 11 */
#define BOARD_PIN_SHTTER_PIN     11

/** @brief 对焦控制引脚端口：GPIOA */
#define BOARD_PIN_FOCUS_PORT     GPIO_PORT_A
/** @brief 对焦控制引脚号：Pin 12 */
#define BOARD_PIN_FOCUS_PIN      12

/*========================== 闪光灯控制 GPIO 引脚 ==========================*/

/** @brief 闪光灯 1 引脚端口：GPIOC */
#define BOARD_PIN_FLASH1_PORT    GPIO_PORT_C
/** @brief 闪光灯 1 引脚号：Pin 12 */
#define BOARD_PIN_FLASH1_PIN     12

/** @brief 闪光灯 2 引脚端口：GPIOC */
#define BOARD_PIN_FLASH2_PORT    GPIO_PORT_C
/** @brief 闪光灯 2 引脚号：Pin 13 */
#define BOARD_PIN_FLASH2_PIN     13

/** @brief 闪光灯 3 引脚端口：GPIOB */
#define BOARD_PIN_FLASH3_PORT    GPIO_PORT_B
/** @brief 闪光灯 3 引脚号：Pin 7 */
#define BOARD_PIN_FLASH3_PIN     7

/** @brief 闪光灯 4 引脚端口：GPIOB */
#define BOARD_PIN_FLASH4_PORT    GPIO_PORT_B
/** @brief 闪光灯 4 引脚号：Pin 5 */
#define BOARD_PIN_FLASH4_PIN     5

/** @brief 闪光灯 5 引脚端口：GPIOB */
#define BOARD_PIN_FLASH5_PORT    GPIO_PORT_B
/** @brief 闪光灯 5 引脚号：Pin 6 */
#define BOARD_PIN_FLASH5_PIN     6

/*========================== 电源与风扇控制 GPIO 引脚 ==========================*/

/** @brief 风扇使能引脚端口：GPIOA */
#define BOARD_PIN_FANEN_PORT     GPIO_PORT_A
/** @brief 风扇使能引脚号：Pin 8 */
#define BOARD_PIN_FANEN_PIN      8

/** @brief DC-DC 开关 1 引脚端口：GPIOC */
#define BOARD_PIN_DCSW1_PORT     GPIO_PORT_C
/** @brief DC-DC 开关 1 引脚号：Pin 0 */
#define BOARD_PIN_DCSW1_PIN      0

/** @brief DC-DC 开关 2 引脚端口：GPIOC */
#define BOARD_PIN_DCSW2_PORT     GPIO_PORT_C
/** @brief DC-DC 开关 2 引脚号：Pin 1 */
#define BOARD_PIN_DCSW2_PIN      1

/** @brief AC 开关 1 引脚端口：GPIOC */
#define BOARD_PIN_ACSW1_PORT     GPIO_PORT_C
/** @brief AC 开关 1 引脚号：Pin 2 */
#define BOARD_PIN_ACSW1_PIN      2

/** @brief 相机电源使能引脚端口：GPIOB */
#define BOARD_PIN_CAMEN_PORT     GPIO_PORT_B
/** @brief 相机电源使能引脚号：Pin 0 */
#define BOARD_PIN_CAMEN_PIN      0

/** @brief 12V 电源使能引脚端口：GPIOC */
#define BOARD_PIN_12VEN_PORT     GPIO_PORT_C
/** @brief 12V 电源使能引脚号：Pin 3 */
#define BOARD_PIN_12VEN_PIN      3

/** @brief 5V 电源使能引脚端口：GPIOB */
#define BOARD_PIN_5VEN_PORT      GPIO_PORT_B
/** @brief 5V 电源使能引脚号：Pin 1 */
#define BOARD_PIN_5VEN_PIN       1

/*========================== 板级复位函数声明 ==========================*/

/**
 * @brief  板级 MCU 复位
 */
void board_reboot(void);

#ifdef __cplusplus
}
#endif

#endif /* _BOARD_H_ */
