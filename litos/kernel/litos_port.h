/**
 * @file    litos_port.h
 * @brief   LITOS RTOS 平台移植层，封装 FreeRTOS 数据类型和宏
 * @author  LITOS Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - 2025-01-01  initial version
 *
 * @details 该头文件将 LITOS 抽象接口映射到 FreeRTOS 的具体实现，
 *          包括任务句柄、队列、信号量、互斥量等类型的重定义，
 *          以及临界区保护、中断控制等底层宏封装。
 */
#ifndef _LITOS_TYPE_H_
#define _LITOS_TYPE_H_

/* FreeRTOS 基础头文件 */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "list.h"
#include "semphr.h"
#include "timers.h"

/**
 * @brief 进入临界区（禁止任务调度）
 * @note  代理到 FreeRTOS 的 vPortEnterCritical()
 */
#define lt_enter_critical()       vPortEnterCritical()

/**
 * @brief 退出临界区（恢复任务调度）
 * @note  代理到 FreeRTOS 的 vPortExitCritical()
 */
#define lt_exit_critical()        vPortExitCritical()

/**
 * @brief 禁用全局中断
 * @note  代理到 FreeRTOS 的 portDISABLE_INTERRUPTS()
 */
#define lt_interrupt_disable()    portDISABLE_INTERRUPTS()

/**
 * @brief 使能全局中断
 * @note  代理到 FreeRTOS 的 portENABLE_INTERRUPTS()
 */
#define lt_interrupt_enable()     portENABLE_INTERRUPTS()

/**
 * @brief LITOS 通用状态码枚举
 */
typedef enum{
	LT_OK        = 0,       /**< 操作成功           */
	LT_ERR       = -100,    /**< 通用错误           */
	LT_ERR_FULL  = -101,    /**< 队列/缓冲区已满     */
	LT_ERR_BUSY  = -102,    /**< 资源忙             */
	LT_ERR_EMPTY = -103,    /**< 队列/缓冲区为空     */
    LT_ERR_TIMEOUT = -104,  /**< 操作超时           */
} lt_status;

/**
 * @brief 队列插入位置枚举
 */
typedef enum{
	Q_POS_BACK      = queueSEND_TO_BACK,   /**< 从队尾插入 */
	Q_POS_FRONT     = queueSEND_TO_FRONT,  /**< 从队首插入 */
	Q_POS_OVERWRITE = queueOVERWRITE,       /**< 覆盖写入   */
} queue_position;


/* 底层类型重定义，将 LITOS 抽象类型映射到 FreeRTOS 具体类型 */
typedef TaskFunction_t          thread_t;         /**< 线程函数类型          */
typedef TaskHandle_t            tid_t;            /**< 线程句柄/ID          */
typedef QueueHandle_t           queue_t;          /**< 队列句柄              */
typedef QueueHandle_t           mutex_t;          /**< 互斥量句柄            */
typedef SemaphoreHandle_t       sem_t;            /**< 信号量句柄            */
typedef TimerCallbackFunction_t timer_callback_t; /**< 定时器回调函数类型     */


typedef unsigned int           size_t;           /**< 内存大小类型          */

/** @brief 无限等待超时值（阻塞直到资源可用） */
#define LT_WAIT_FOREVER        0xFFFFFFFF

/* CMSIS 编译器相关头文件 */
#if   defined ( __CC_ARM )
  #include "cmsis_armcc.h"
#elif defined (__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050)
  #include "cmsis_armclang.h"
#elif defined ( __GNUC__ )
  #include "cmsis_gcc.h"
#endif

#endif
