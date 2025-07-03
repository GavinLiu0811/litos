#include "stimer.h"
#include "litos.h"
#include <string.h>

void soft_timer_manager_init(struct soft_timer_manager_s *man)
{
    for(int i = 0; i < LT_MAX_OBJ_NAME_LEN; i++){
        man->timer_list[i].name[0] = 0;
    }

    man->lock = lt_mutex_create();

    man->timer = 0;
}

int soft_timer_manager_add_timer(struct soft_timer_manager_s *man, char *name, unsigned int period, bool auto_reload, stimer_callback_t cb, int param)
{
    struct soft_timer_s *new_timer = NULL;
    int timer_id = -6;

    if(man == NULL){
        return -1;
    }

    if(period < 1){
        period = 0;
    }

    if(lt_mutex_take(man->lock, 10000) == LT_OK){
        for(int i = 0; i < LT_MAX_OBJ_NAME_LEN; i++){
            if(man->timer_list[i].name[0] == 0){
                new_timer = &(man->timer_list[i]);
                timer_id = i;
                break;
            }
        }

        if(new_timer == NULL){
            lt_mutex_release(man->lock);
            return -2;
        }

        strcpy(new_timer->name, name);
        
        new_timer->period = period;
        new_timer->callback = cb;
        new_timer->auto_reload = auto_reload;
        new_timer->enable = false;
        new_timer->param  = param;

        lt_mutex_release(man->lock);
    }
    return timer_id;
}

int soft_timer_manager_delete_timer(struct soft_timer_manager_s *man, int timer_id)
{
    if(man == NULL){
        return -1;
    }

    if(timer_id < 0 || timer_id >= SOFT_TIMER_NUM_MAX){
        return -2;
    }

    if(lt_mutex_take(man->lock, 10000) == LT_OK){
        man->timer_list[timer_id].name[0] = 0;

        lt_mutex_release(man->lock);
    }

    return 0;
}

int soft_timer_manager_start_timer(struct soft_timer_manager_s *man, int timer_id, int delay)
{
    if(man == NULL){
        return -1;
    }

    if(timer_id < 0 || timer_id >= SOFT_TIMER_NUM_MAX){
        return -2;
    }

    if(man->timer_list[timer_id].callback == NULL){
        return -3;
    }

    if(man->timer_list[timer_id].period == 0){
        return -4;
    }

    man->timer_list[timer_id].exec_time = man->timer_list[timer_id].period + man->timer + delay;
    man->timer_list[timer_id].enable = true;

    return 0;
}

int soft_timer_manager_stop_timer(struct soft_timer_manager_s *man, int timer_id)
{
    if(man == NULL){
        return -1;
    }

    if(timer_id < 0 || timer_id >= SOFT_TIMER_NUM_MAX){
        return -2;
    }

    man->timer_list[timer_id].enable = false;

    return 0;
}

int soft_timer_manager_set_period(struct soft_timer_manager_s *man, int timer_id, unsigned period)
{
    if(man == NULL){
        return -1;
    }

    if(timer_id < 0 || timer_id >= SOFT_TIMER_NUM_MAX){
        return -2;
    }

    man->timer_list[timer_id].period = period;

    return 0;
}

int soft_timer_manager_run(struct soft_timer_manager_s *man, unsigned int time)
{
    struct soft_timer_s *timer;
    man->timer = time;

    for(int i = 0; i < SOFT_TIMER_NUM_MAX; i++){
        timer = &(man->timer_list[i]);
        
        if(timer->enable == true){
            if(timer->exec_time <= man->timer){
                if(timer->callback != NULL){
                    timer->callback(timer->param);
                }

                if(timer->auto_reload == true){
                    timer->exec_time = man->timer + timer->period;
                }else{
                    timer->enable = false;
                }
            }
        }
    }
}
