#ifndef _EVENTS_H_
#define _EVENTS_H_

#include "litos.h"
#include <stdbool.h>
#include <stdint.h>

#define EVENTS_NAME_LENGTH_MAX   LT_MAX_OBJ_NAME_LEN
#define EVENTS_NUM_MAX           64

#ifdef __cplusplus
extern "C" {
#endif
    

struct event_s{
    char name[EVENTS_NAME_LENGTH_MAX];
    int param;
    uint64_t timestamp;
    bool used;
};

struct event_group_s{
    struct event_s events[EVENTS_NUM_MAX];
    mutex_t  lock;
};

void event_group_init(struct event_group_s *group);
int  event_group_send(struct event_group_s *group,char *name,int param);
int  event_group_recv(struct event_group_s *group,char *name,int *param);
void event_group_delete(struct event_group_s *group,char *name);


void event_init(void);
void event_send(char *name,int param);
int  event_recv(char *name,int *param);
void event_delete(char *name);


#ifdef __cplusplus
}
#endif

#endif
