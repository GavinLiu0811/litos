#ifndef _LITOS_IPC_H_
#define _LITOS_IPC_H_

#include "litos_port.h"


#ifdef __cplusplus
extern "C" {
#endif

/***** queue *****/
queue_t lt_queue_create(const unsigned int queue_length, const unsigned int item_size);
lt_status lt_queue_send(queue_t que, const void * const buffer,unsigned int timeout,queue_position pos);
lt_status lt_queue_recv(queue_t que, void*  buffer,unsigned int timeout);
lt_status lt_queue_delete(queue_t que);


/**** mutex ****/

mutex_t lt_mutex_create(void);
lt_status lt_mutex_take(mutex_t lock, uint32_t millisec);
lt_status lt_mutex_release (mutex_t lock);
lt_status lt_mutex_delete (mutex_t lock);

/***** semaphore *****/

sem_t lt_semaphore_create (int32_t count);
lt_status lt_semaphore_wait (sem_t sem, uint32_t timeout);
lt_status lt_semaphore_release (sem_t sem);
lt_status lt_semaphore_delete (sem_t sem);


#ifdef __cplusplus
}
#endif

#endif
