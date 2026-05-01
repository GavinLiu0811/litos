/**
 * @file    irq.c
 * @brief   中断管理功能实现
 * @author  LITOS Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - 2025-01-01  initial version
 */
#include "irq.h"

/**
 * @brief  检测当前是否处于中断上下文
 * @retval true  当前在 ISR 中或调度器尚未启动
 * @retval false 当前在普通线程上下文
 * @note   调度器未启动时也视为中断上下文，以阻止非法调度操作
 */
/* cppcheck-suppress misra-c2012-17.3 */
bool lt_in_interrupt(void)
{
    bool ret = false;
    /* 检查 IPSR 寄存器判断是否在真实中断中 */
    if (__get_IPSR() != 0U) {
        ret = true;
    } else if (xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED) {
        /* 调度器尚未启动时也视为中断上下文，防止非法操作 */
        ret = true;
    } else {
        /* 不在中断中 */
    }
    return ret;
}


/**
 * @brief  标记进入中断上下文
 * @note   当前实现为空操作，保留供将来扩展
 */
/* cppcheck-suppress misra-c2012-8.7 */
void lt_enter_interrupt(void)
{
    (void)0;
}

/**
 * @brief  标记退出中断上下文
 * @note   当前实现为空操作，保留供将来扩展
 */
/* cppcheck-suppress misra-c2012-8.7 */
void lt_exit_interrupt(void)
{
    (void)0;
}