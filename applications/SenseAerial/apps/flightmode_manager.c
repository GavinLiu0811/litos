#include "flightmode_manager.h"
#include "string.h"
#include "uorb.h"
#include "hrtimer.h"
#include "lsh.h"
#include "events.h"

static struct flight_mode_s *flight_mode_supported[FLIGHTMODE_NUM_MAX];
static mutex_t flightmode_mutex;

struct flight_mode_s         *flight_mode_current;
struct flight_mode_s         *flight_mode_last;
struct controller_mode_s      flight_mode_controller_mode;
struct controller_setpoint_s  flight_mode_setpoint;
struct flight_mode_data_s     flight_mode_data;

char  flight_mode_new_mode_name[LT_MAX_OBJ_NAME_LEN];
bool  flight_mode_new_mode_need_switch;
mutex_t flightmode_new_mode_switch_mutex;

orb_topic_t fmode_control_setpoint_id ;
orb_topic_t fmode_control_mode_id;

int flightmode_register(struct flight_mode_s *mode,char *name)
{
    int ret = -1;
    int i;
    int name_len;

    name_len = strlen(name);

    if(name_len > LT_MAX_OBJ_NAME_LEN){
        return -2;
    }

    lt_enter_critical();
    for(i = 0;i < FLIGHTMODE_NUM_MAX; i++){
        if(flight_mode_supported[i] == NULL){
            memset(mode->name,0x00,LT_MAX_OBJ_NAME_LEN);
            memcpy(mode->name,name,name_len);
            flight_mode_supported[i] = mode;
            ret = 0;
            break;
        }
    }
    lt_exit_critical();
    return ret;
}

int  flightmode_unregister(struct flight_mode_s *mode)
{
    int ret = -1;
    int i;

    lt_enter_critical();
    for(i = 0;i < FLIGHTMODE_NUM_MAX; i++){
        if(flight_mode_supported[i] == mode){
            flight_mode_supported[i] = 0;
            ret = 0;
            break;
        }
    }
    lt_exit_critical();
    return ret;
}

void flightmode_get_current(char *mode)
{
    if(flight_mode_current != NULL){
        strcpy(mode,flight_mode_current->name);
    }
}

void flightmode_get_last(char *mode)
{
    if(flight_mode_current != NULL){
        strcpy(mode,flight_mode_last->name);
    }
}

void flightmode_set_controller_mode(struct controller_mode_s *mode)
{
    memcpy(&flight_mode_controller_mode,mode,sizeof(flight_mode_controller_mode));
}

void flightmode_set_setpoint(struct controller_setpoint_s *sp)
{
    memcpy(&flight_mode_setpoint,sp,sizeof(flight_mode_setpoint));
}

void flightmode_get_controller_mode(struct controller_mode_s *mode)
{
    memcpy(mode,&flight_mode_controller_mode,sizeof(flight_mode_controller_mode));
}

void flightmode_get_setpoint(struct controller_setpoint_s *sp)
{
    memcpy(sp,&flight_mode_setpoint,sizeof(flight_mode_setpoint));
}

void flightmode_get_data(struct flight_mode_data_s *dat)
{
    memcpy(dat,&flight_mode_data,sizeof(flight_mode_data));
}

void flightmode_reset_att_controller(void)
{
    event_send("CTRL ATT RESET",0);
}

void flightmode_reset_throttle(float thr)
{
    event_send("CTRL THR RESET",(int)thr);
}

void flightmode_reset_pos_controller(void)
{
    event_send("CTRL POS RESET",0);
}

int  flightmode_set(char *mode_name)
{
    int ret;
    int name_len;
    
    if(lt_mutex_take(flightmode_new_mode_switch_mutex,1000) == LT_OK){
        name_len = strlen(mode_name);

        if(name_len > LT_MAX_OBJ_NAME_LEN){
            ret = -1;
        }else{
            flight_mode_new_mode_need_switch = true;
            memset(flight_mode_new_mode_name,0x00,LT_MAX_OBJ_NAME_LEN);
            memcpy(flight_mode_new_mode_name,mode_name,name_len);
        }

        lt_mutex_release(flightmode_new_mode_switch_mutex);
    }
}


int  flightmode_switch_mode(void)
{
    int ret;
    int i;
    struct flight_mode_s *new_mode = NULL;

    if(lt_mutex_take(flightmode_new_mode_switch_mutex,1000) == LT_OK){
        if(flight_mode_new_mode_need_switch == true){
            flight_mode_new_mode_need_switch = false;

            if(flight_mode_current != NULL){
                if(strcmp(flight_mode_new_mode_name,flight_mode_current->name) == 0){
                    ret = -2;
                    goto __FOUT;
                }
            }

            for(i = 0;i < FLIGHTMODE_NUM_MAX; i++){
                if(flight_mode_supported[i] == NULL){
                    continue;
                }

                if(strcmp(flight_mode_new_mode_name,flight_mode_supported[i]->name) == 0){
                    new_mode = flight_mode_supported[i];
                    break;
                }
            }

            if(new_mode == NULL){
                ret = -3;
                goto __FOUT;
            }

            if(new_mode->inited != true){
                if(new_mode->init == NULL){
                    ret = -4;
                    goto __FOUT;
                }
                
                ret = new_mode->init();
                if(ret != 0){
                    ret = -5;
                    goto __FOUT;
                }
                new_mode->inited = true;
            }
            
            if(new_mode->enter == NULL || new_mode->update == NULL){
                ret = -6;
                goto __FOUT;
            }
            
            ret = new_mode->enter();
            if(ret != 0){
                ret = -7;
                goto __FOUT;
            }

            if(flight_mode_current == NULL){
                flight_mode_current = new_mode;
            }else{
                if(flight_mode_current->leave != NULL){
                    flight_mode_current->leave();
                }
                flight_mode_last = flight_mode_current;;
                flight_mode_current = new_mode;
            }
            ret = 1;
            goto __FOUT;
        }
        ret = 0;
    }else{
        return -8;
    }

__FOUT:
    lt_mutex_release(flightmode_new_mode_switch_mutex);
    return ret; 
}


void stop_mode_register(void);
void attitude_mode_register(void);
void altitude_mode_register(void);
void takeoff_mode_register(void);
void velctl_mode_register(void);
void posctl_mode_register(void);
void auto_mode_register(void);
void land_mode_register(void);

void flightmode_init(void)
{
    stop_mode_register();
    altitude_mode_register();
    attitude_mode_register();
    takeoff_mode_register();
    velctl_mode_register();
    posctl_mode_register();
    auto_mode_register();
    land_mode_register();
}

void flightmode_thread(void *argv)
{
    uint64_t now,last;
    int   result_mode_switch;
    float dt;

    orb_id_t  fmode_manual_id;
    orb_id_t  fmode_att_id;
    orb_id_t  fmode_local_pos_id;
    orb_id_t  fmode_system_id;
    orb_id_t  fmode_ex_pos_sp_id;
    
    fmode_control_setpoint_id = orb_advertise("fmode_setpoint",sizeof(struct controller_setpoint_s));
    fmode_control_mode_id     = orb_advertise("control_mode",sizeof(struct controller_mode_s));
    
    fmode_manual_id       = orb_subscribe("manual");
    fmode_att_id          = orb_subscribe("attitude");
    fmode_local_pos_id    = orb_subscribe("local_pos");
    fmode_system_id       = orb_subscribe("system");
    fmode_ex_pos_sp_id    = orb_subscribe("EX_POS_SP");

    memset(&flight_mode_data, 0x00, sizeof(flight_mode_data));

    flightmode_mutex = lt_mutex_create();
    if(flightmode_mutex == NULL){
        lsh_printf("[FMODE] Failed to create mode mutex\r\n");
    }

    flightmode_new_mode_switch_mutex = lt_mutex_create();
    if(flightmode_new_mode_switch_mutex == NULL){
        lsh_printf("[FMODE] Failed to create switch mutex\r\n");
    }

    flightmode_init();
    flightmode_set("STOP");
    
    last = hrtimer_get_us();
    lt_msleep(5);
    
    while(1){  
        now = hrtimer_get_us();
        dt = (float)(now - last) * 1e-6f;
        last = now;
        
        orb_copy(fmode_att_id,       &flight_mode_data.att,        sizeof(flight_mode_data.att),0);
        orb_copy(fmode_manual_id,    &flight_mode_data.manual,     sizeof(flight_mode_data.manual),0);
        orb_copy(fmode_local_pos_id, &flight_mode_data.local_pos,  sizeof(flight_mode_data.local_pos),0);
        orb_copy(fmode_system_id,    &flight_mode_data.system,     sizeof(flight_mode_data.system),0);
        orb_copy(fmode_ex_pos_sp_id, &flight_mode_data.ex_pos_sp,  sizeof(flight_mode_data.ex_pos_sp),0);
            
        
        if(lt_mutex_take(flightmode_mutex,1000) == LT_OK){
            result_mode_switch = flightmode_switch_mode();
            if(result_mode_switch > 0){
                pilink_log_and_print("[FMODE]Switch to new mode %s\r\n",flight_mode_current->name);
            }

            if(result_mode_switch < 0){
                pilink_log_and_print("[FMODE]Failed to switch mode %s, reason is %d\r\n",flight_mode_new_mode_name,result_mode_switch);
            }

            if(flight_mode_current != NULL){
                if(flight_mode_current->update != NULL){
                    flight_mode_current->update(dt); 
                }
                flight_mode_setpoint.timestamp = flight_mode_data.att.timestamp;
                orb_publish(fmode_control_setpoint_id,&flight_mode_setpoint,sizeof(flight_mode_setpoint));
                orb_publish(fmode_control_mode_id,&flight_mode_controller_mode,sizeof(flight_mode_controller_mode));
            }
            lt_mutex_release(flightmode_mutex);
        }
        
        lt_msleep(10);
    }
}

void flightmode_start(void)
{
    lt_thread_create(flightmode_thread,(char *)"fmode manager",1024,NULL,20);
}
