#include "stimer.h"
#include "litos.h"
#include <string.h>

void soft_timer_manager_init(struct soft_timer_manager_s *man)
{
    int i;
    for (i = 0; i < LT_MAX_OBJ_NAME_LEN; i = i + 1) {
        man->timer_list[i].name[0] = (char)0;
    }

    man->lock = lt_mutex_create();

    man->timer = 0U;
}

int soft_timer_manager_add_timer(struct soft_timer_manager_s *man, char *name, unsigned int period, bool auto_reload, stimer_callback_t cb, int param)
{
    struct soft_timer_s *new_timer = NULL;
    int timer_id = -6;
    int i;
    unsigned int period_local = period;

    if (man != NULL) {
        if (period_local < 1U) {
            period_local = 0U;
        }

        if (lt_mutex_take(man->lock, 10000U) == LT_OK) {
            for (i = 0; i < LT_MAX_OBJ_NAME_LEN; i = i + 1) {
                if (man->timer_list[i].name[0] == (char)0) {
                    new_timer = &(man->timer_list[i]);
                    timer_id = i;
                    break;
                }
            }

            if (new_timer == NULL) {
                timer_id = -2;
            } else {
                (void)strcpy(new_timer->name, name);

                new_timer->period = period_local;
                new_timer->callback = cb;
                new_timer->auto_reload = auto_reload;
                new_timer->enable = false;
                new_timer->param = param;
            }

            (void)lt_mutex_release(man->lock);
        }
    } else {
        timer_id = -1;
    }
    return timer_id;
}

int soft_timer_manager_delete_timer(struct soft_timer_manager_s *man, int timer_id)
{
    int ret = -1;

    if (man == NULL) {
        ret = -1;
    } else if ((timer_id < 0) || (timer_id >= SOFT_TIMER_NUM_MAX)) {
        ret = -2;
    } else {
        if (lt_mutex_take(man->lock, 10000U) == LT_OK) {
            man->timer_list[timer_id].name[0] = (char)0;
            (void)lt_mutex_release(man->lock);
        }
        ret = 0;
    }
    return ret;
}

int soft_timer_manager_start_timer(struct soft_timer_manager_s *man, int timer_id, int delay)
{
    int ret = 0;

    if (man == NULL) {
        ret = -1;
    } else if ((timer_id < 0) || (timer_id >= SOFT_TIMER_NUM_MAX)) {
        ret = -2;
    } else if (man->timer_list[timer_id].callback == NULL) {
        ret = -3;
    } else if (man->timer_list[timer_id].period == 0U) {
        ret = -4;
    } else {
        man->timer_list[timer_id].exec_time = (man->timer_list[timer_id].period + man->timer + (unsigned int)delay);
        man->timer_list[timer_id].enable = true;
        ret = 0;
    }
    return ret;
}

int soft_timer_manager_stop_timer(struct soft_timer_manager_s *man, int timer_id)
{
    int ret = 0;

    if (man == NULL) {
        ret = -1;
    } else if ((timer_id < 0) || (timer_id >= SOFT_TIMER_NUM_MAX)) {
        ret = -2;
    } else {
        man->timer_list[timer_id].enable = false;
        ret = 0;
    }
    return ret;
}

int soft_timer_manager_set_period(struct soft_timer_manager_s *man, int timer_id, unsigned int period)
{
    int ret = 0;

    if (man == NULL) {
        ret = -1;
    } else if ((timer_id < 0) || (timer_id >= SOFT_TIMER_NUM_MAX)) {
        ret = -2;
    } else {
        man->timer_list[timer_id].period = period;
        ret = 0;
    }
    return ret;
}

int soft_timer_manager_run(struct soft_timer_manager_s *man, unsigned int time)
{
    struct soft_timer_s *timer;
    int i;

    man->timer = time;

    for (i = 0; i < SOFT_TIMER_NUM_MAX; i = i + 1) {
        timer = &(man->timer_list[i]);

        if (timer->enable == true) {
            if (timer->exec_time <= man->timer) {
                if (timer->callback != NULL) {
                    timer->callback(timer->param);
                }

                if (timer->auto_reload == true) {
                    timer->exec_time = man->timer + timer->period;
                } else {
                    timer->enable = false;
                }
            }
        }
    }
    return 0;
}
