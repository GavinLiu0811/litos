#include "mm.h"

#ifdef __cplusplus
extern "C" {
#endif

/*   memory manage */	
	
void *lt_malloc(int size)
{
	return pvPortMalloc(size);
}

void lt_free(void* pv)
{
	vPortFree(pv);
}


#ifdef __cplusplus
}
#endif
