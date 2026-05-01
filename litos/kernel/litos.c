/**
 * @file    litos.c
 * @brief   LITOS RTOS 核心接口实现
 * @author  LITOS Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - 2025-01-01  initial version
 */
#include "litos.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  获取当前系统滴答计数
 * @return 当前系统运行以来的 tick 数
 * @note   该函数代理到 FreeRTOS 的 xTaskGetTickCount()
 */
extern unsigned int lt_get_tick_count(void)
{
    return (unsigned int)xTaskGetTickCount();
}


#ifdef __cplusplus
}
#endif
