#include "litos.h"
	
volatile unsigned char lt_interrupt_nest;

void lt_enter_interrupt(void)
{
}

void lt_exit_interrupt(void)
{
}

unsigned char lt_get_interrupt_nest(void)
{
	return lt_interrupt_nest;
}

