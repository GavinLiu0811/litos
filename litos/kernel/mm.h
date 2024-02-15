#ifndef _LITOS_MM_H_
#define _LITOS_MM_H_

#include <litos_port.h>

/***** memory *****/
#ifdef __cplusplus
extern "C" {
#endif
void *lt_malloc(int size);
void lt_free(void* pv);

#ifdef __cplusplus
}
#endif


#endif
