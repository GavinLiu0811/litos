#include "irq.h"

/* cppcheck-suppress misra-c2012-17.3 */
bool lt_in_interrupt(void)
{
    bool ret = false;
    /* real interrupt */
    if (__get_IPSR() != 0U) {
        ret = true;
    } else if (xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED) {
        /* scheduler is not running, we can consider as "ISR" too */
        ret = true;
    } else {
        /* not in interrupt */
    }
    return ret;
}


/* cppcheck-suppress misra-c2012-8.7 */
void lt_enter_interrupt(void)
{
    (void)0;
}

/* cppcheck-suppress misra-c2012-8.7 */
void lt_exit_interrupt(void)
{
    (void)0;
}