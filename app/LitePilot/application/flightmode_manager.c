#include "flightmode_manager.h"
#include "string.h"
#include "uorb.h"
#include "hrtimer.h"
#include "lsh.h"

struct flight_mode_s        *flight_mode_supported[FLIGHTMODE_NUM_MAX];
struct flight_mode_s        *flight_mode_current;
struct flight_mode_s        *flight_mode_last;
struct controller_mode_s     flight_mode_controller_mode;
struct controller_setpoint_s flight_mode_setpoint;
struct flight_mode_data_s    flight_mode_data;

mutex_t flightmode_mutex;

int flightmode_register(struct flight_mode_s *mode,char *name)
{
    int ret = -1;
    int i;
    int name_len;

    name_len = strlen(name);

    if(name_len > LT_MAX_OBJ_NAME_LEN){
        return -2;
    }

    for(i = 0;i < FLIGHTMODE_NUM_MAX; i++){
        if(flight_mode_supported[i] == NULL){
            //strncpy(mode->name,name,name_len);
            mode->name = name;
            flight_mode_supported[i] = mode;
            ret = 0;
            break;
        }
    }
    return ret;
}
int  flightmode_unregister(struct flight_mode_s *mode)
{
    int ret = -1;
    int i;

    for(i = 0;i < FLIGHTMODE_NUM_MAX; i++){
        if(flight_mode_supported[i] == mode){
            flight_mode_supported[i] = 0;
            ret = 0;
            break;
        }
    }
    return ret;
}


int  flightmode_set(char *mode_name)
{
    int ret = -1;
    int i;
    int new_name_len;
    int name_len;
    struct flight_mode_s *new_mode = NULL;

    new_name_len = strlen(mode_name);

    if(new_name_len > LT_MAX_OBJ_NAME_LEN){
        return ret;
    }
    
    if(lt_mutex_take(flightmode_mutex,10000) == LT_OK){
        if(flight_mode_current != NULL){
            if(strncmp(mode_name,flight_mode_current->name,new_name_len) == 0){
                ret = -2;
                goto __OUT;
            }
        }

        for(i = 0;i < FLIGHTMODE_NUM_MAX; i++){
            if(flight_mode_supported[i] == NULL){
                continue;
            }
            name_len = strlen(flight_mode_supported[i]->name);
            if(new_name_len == name_len){
                if(strncmp(mode_name,flight_mode_supported[i]->name,name_len) == 0){
                    new_mode = flight_mode_supported[i];
                    break;
                }
            } 
        }

        if(new_mode == NULL){
            ret = -3;
            goto __OUT;
        }
        if(new_mode->init == NULL){
            ret = -4;
            goto __OUT;
        }
        
        ret = new_mode->init();
        if(ret != 0){
            ret = -5;
            goto __OUT;
        }
        
        if(new_mode->enter == NULL || new_mode->update == NULL){
            ret = -6;
            goto __OUT;
        }
        
        ret = new_mode->enter();
        if(ret != 0){
            ret = -7;
            goto __OUT;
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
    }else{
        return -8;
    }
    
__OUT:
    lt_mutex_release(flightmode_mutex);
    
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

void stop_mode_register(void);
void attitude_mode_register(void);
void altitude_mode_register(void);

void flightmode_init(void)
{
    stop_mode_register();
    attitude_mode_register();
    altitude_mode_register();
}



void flightmode_thread(void *argv)
{
    uint64_t now,last;
    float dt;
    orb_topic_t control_setpoint_id ;
    orb_topic_t control_mode_id;

    orb_id_t  fmode_manual_id;
    orb_id_t  fmode_att_id;
    orb_id_t  fmode_local_pos_id;
    
    control_setpoint_id = orb_advertise("fmode_setpoint",sizeof(struct controller_setpoint_s));
    control_mode_id     = orb_advertise("control_mode",sizeof(struct controller_mode_s));
    
    fmode_manual_id = orb_subscribe("manual");
    fmode_att_id    = orb_subscribe("att");
    fmode_local_pos_id    = orb_subscribe("local_pos");
    
    flightmode_mutex = lt_mutex_create();
    if(flightmode_mutex == NULL){
        lsh_printf("[FMODE] Failed to create mutex\r\n");
    }

    flightmode_init();
    
    flightmode_set("STOP");
    
    last = hrtimer_get_us();
    lt_msleep(5);
    
    
    while(1){  
        
        now = hrtimer_get_us();
        dt = (float)(now - last) * 1e-6f;
        last = now;
        
        orb_copy(fmode_att_id,&flight_mode_data.att,sizeof(flight_mode_data.att),0);
        orb_copy(fmode_manual_id,&flight_mode_data.manual,sizeof(flight_mode_data.manual),0);
        orb_copy(fmode_local_pos_id,&flight_mode_data.local_pos,sizeof(flight_mode_data.local_pos),0);
        
        if(flight_mode_current != NULL){
            if(flight_mode_current->update != NULL){
                flight_mode_current->update(dt);
                
                orb_publish(control_setpoint_id,&flight_mode_setpoint,sizeof(flight_mode_setpoint));
                orb_publish(control_mode_id,&flight_mode_controller_mode,sizeof(flight_mode_controller_mode));
            }
        }
        
        lt_msleep(5);
    }
}

void flightmode_start(void)
{
    lt_thread_create(flightmode_thread,(char *)"fmode manager",256,NULL,20);
}
