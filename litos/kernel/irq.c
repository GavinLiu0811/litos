#include "litos.h"
#ifdef __cplusplus
extern "C" {
#endif
	
volatile unsigned char lt_interrupt_nest;

void lt_enter_interrupt(void)
{
	lt_interrupt_disable();
	lt_interrupt_nest++;
	lt_interrupt_enable();
}

void lt_exit_interrupt(void)
{
	lt_interrupt_disable();
	lt_interrupt_nest--;
	lt_interrupt_enable();
}

unsigned char lt_get_interrupt_nest(void)
{
	return lt_interrupt_nest;
}

int lt_in_interrupr(void)
{
	return (int)(lt_interrupt_nest > 0);
}
#ifdef __cplusplus
}
#endif
