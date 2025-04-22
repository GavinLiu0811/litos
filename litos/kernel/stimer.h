#ifndef _LITOS_STIMER_H_
#define _LITOS_STIMER_H_

#include "litos_port.h"

#ifdef __cplusplus
extern "C" {
#endif


#define SOFT_TIMER_NUM_MAX  32

struct soft_timer_s;
typedef void (*stimer_callback_t)(int param);

struct soft_timer_s{
    int  param;
    unsigned int exec_time;
    unsigned int period;
    char name[LT_MAX_OBJ_NAME_LEN];
    bool auto_reload;
    bool enable;
    stimer_callback_t callback;
};

struct soft_timer_manager_s{
    mutex_t lock;
    struct soft_timer_s timer_list[SOFT_TIMER_NUM_MAX];
    unsigned int timer;
};

void  soft_timer_manager_init(struct soft_timer_manager_s *man);
int   soft_timer_manager_add_timer(struct soft_timer_manager_s *man, char *name, unsigned int period, bool auto_reload, stimer_callback_t cb, int param);
int   soft_timer_manager_delete_timer(struct soft_timer_manager_s *man, int timer_id);
int   soft_timer_manager_start_timer(struct soft_timer_manager_s *man, int timer_id, int delay);
int   soft_timer_manager_stop_timer(struct soft_timer_manager_s *man, int timer_id);
int   soft_timer_manager_set_period(struct soft_timer_manager_s *man, int timer_id, unsigned period);
int   soft_timer_manager_set_param(struct soft_timer_manager_s *man, int timer_id, int param);
int   soft_timer_manager_run(struct soft_timer_manager_s *man, unsigned int time);


#ifdef __cplusplus
}
#endif

#endif
