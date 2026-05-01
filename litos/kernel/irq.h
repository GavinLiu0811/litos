/**
 * @file    irq.h
 * @brief   中断管理接口定义，提供中断上下文检测及进入/退出控制
 * @author  LITOS Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - 2025-01-01  initial version
 */
#ifndef _LITOS_IRQ_H_
#define _LITOS_IRQ_H_

#include "litos_port.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 检测中断是否被屏蔽
 * @retval true  中断被屏蔽（PRIMASK 或 BASEPRI 被设置）
 * @retval false 中断未被屏蔽
 */
#define IS_IRQ_MASKED()           ((__get_PRIMASK() != 0U) || (__get_BASEPRI() != 0U))

/**
 * @brief 检测当前是否在中断模式下
 * @retval true  当前处于中断服务程序（IPSR != 0）
 * @retval false 当前处于线程模式
 */
#define IS_IRQ_MODE()             (__get_IPSR() != 0U)

/**
 * @brief  检查当前是否处于中断上下文
 * @retval true  当前在中断服务程序或调度器未启动
 * @retval false 当前在普通线程上下文
 */
bool lt_in_interrupt(void);

/**
 * @brief  标记进入中断上下文
 * @note   当前为空操作，保留供将来扩展
 */
void lt_enter_interrupt(void);

/**
 * @brief  标记退出中断上下文
 * @note   当前为空操作，保留供将来扩展
 */
void lt_exit_interrupt(void);

#ifdef __cplusplus
}
#endif

#endif
