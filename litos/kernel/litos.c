#include "litos.h"

#ifdef __cplusplus
extern "C" {
#endif

extern unsigned int lt_get_tick_count(void)
{
    return (unsigned int)xTaskGetTickCount();
}


#ifdef __cplusplus
}
#endif
