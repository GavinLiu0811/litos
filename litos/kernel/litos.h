/**
 * @file    litos.h
 * @brief   LITOS RTOS 主头文件，包含所有核心模块接口
 * @author  LITOS Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - 2025-01-01  initial version
 */
#ifndef _LITOS_H_
#define _LITOS_H_

#include "litos_config.h"
#include "litos_port.h"

/* 核心模块头文件 */
#include "thread.h"
#include "mm.h"
#include "ipc.h"
#include "irq.h"

/* 设备驱动框架头文件 */
#if LT_USING_DEVICE == 1
#include "vfs.h"
#include "device.h"
#include "spi.h"
#include "i2c.h"
#include "serial.h"
#endif

/**
 * @brief  获取当前系统滴答计数
 * @return 当前系统运行以来的 tick 数
 */
#ifdef __cplusplus
extern "C" {
#endif
unsigned int lt_get_tick_count(void);
#ifdef __cplusplus
}
#endif


#endif
