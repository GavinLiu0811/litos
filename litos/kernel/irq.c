#include "irq.h"

bool lt_in_interrupt(void)
{
    /* real interrupt */
    if (__get_IPSR() != 0U) {
        return true;
    }
    /* scheduler is not running, we can consider as “ISR” too */
    if (xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED) {
        return true;
    }
    return false;  /* 剩下都是线程上下文 */
}


void lt_enter_interrupt(void)
{

}

void lt_exit_interrupt(void)
{

}