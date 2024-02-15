#include "events.h"
#include "string.h"

#include "app_pilink.h"

void event_group_init(struct event_group_s *group)
{
    if(group == NULL){
        return;
    }
    
    memset(group,0x00,sizeof(struct event_group_s));
    group->lock = lt_mutex_create();
}

static int event_group_find(struct event_group_s *group,char *name)
{
    int i;
    int len = strlen(name);
    
    if(len > EVENTS_NAME_LENGTH_MAX){
        return -1;
    }
    
    for(i = 0; i < EVENTS_NUM_MAX;i++){
        if(group->events[i].used == true){
            if(strncmp(name,group->events[i].name,len) == 0){
                return i;
            }
        }
    }
     
    return -1;
}

int event_group_send(struct event_group_s *group,char *name,int param)
{
    int len = strlen(name);
    int index;
    int ret = 0;
    
    if(len > EVENTS_NAME_LENGTH_MAX){
        return ret;
    }
    
    if(lt_mutex_take(group->lock,2000) == LT_OK){
        index = event_group_find(group,name);
        if(index >= 0){
            group->events[index].param = param;
            ret = 1;
        }else{
            for(index = 0; index < EVENTS_NUM_MAX; index++){
                if(group->events[index].used == false){
                    strncpy(group->events[index].name,name,len);
                    group->events[index].used = true;
                    group->events[index].param = param;
                    ret = 1;
                    break;
                }
            }
        }
        lt_mutex_release(group->lock);
    }
    return ret;
}

int event_group_recv(struct event_group_s *group,char *name,int *param)
{
    int index;
    int ret = 0;
    
    if(lt_mutex_take(group->lock,2000) == LT_OK){
        index = event_group_find(group,name);
        
        if(index >= 0){
            if(param != NULL){
                *param = group->events[index].param;
            }
            ret = 1;
        }
        lt_mutex_release(group->lock);
    }
    return ret;
}

void event_group_delete(struct event_group_s *group,char *name)
{
    int index;
    
    if(lt_mutex_take(group->lock,2000) == LT_OK){
        index = event_group_find(group,name);
        
        if(index >= 0){
            group->events[index].used = false;
        }
        lt_mutex_release(group->lock);
    }
}

struct event_group_s event_group;

void event_init(void)
{
    event_group_init(&event_group);
}

void event_send(char *name,int param)
{
    pilink_log_and_print("[NEW EVENT]name: %s param: %d\r\n",name,param);
    event_group_send(&event_group,name,param);
}

int event_recv(char *name,int *param)
{
    return event_group_recv(&event_group,name,param);
}

void event_delete(char *name)
{
    event_group_delete(&event_group,name);
}
