#include "param_manager.h"
#include "litos.h"
#include "uorb.h"
#include "param.h"

orb_topic_t param_topic;
struct param_update_s  param_update_data;
struct param_manager_s param_maneger;
mutex_t param_lock;

void param_init(void)
{
    param_lock = lt_mutex_create();
    param_manager_init(&param_maneger);
    
    param_topic = orb_advertise("param_update",sizeof(struct param_update_s));
    param_update_data.updated_time = 0;
}

void param_set(char *name,float val)
{
    if(lt_mutex_take(param_lock,10000) == LT_OK){   
        param_manager_set(&param_maneger,name,val);
        lt_mutex_release(param_lock);
        param_notify_change();
    }
}

int  param_get(char *name,float *val)
{
    int ret;
    if(lt_mutex_take(param_lock,10000) == LT_OK){   
        ret = param_manager_get(&param_maneger,name,val);
        lt_mutex_release(param_lock);
    }
    return ret;
}

int param_save(void)
{
    return 0;
}

int param_load(void)
{
    param_notify_change();
    return 0;
}

void param_notify_change(void)
{
    param_update_data.updated_time++;
    orb_publish(param_topic,&param_update_data,sizeof(param_update_data));
}
