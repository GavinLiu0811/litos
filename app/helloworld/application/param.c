#include "param_manager.h"
#include "litos.h"

struct param_manager_s param_maneger;
mutex_t param_lock;

void param_init(void)
{
    param_lock = lt_mutex_create();
    param_manager_init(&param_maneger);
}

void param_set(char *name,float val)
{
    if(lt_mutex_take(param_lock,10000) == LT_OK){   
        param_manager_set(&param_maneger,name,val);
        lt_mutex_release(param_lock);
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
    return 0;
}
