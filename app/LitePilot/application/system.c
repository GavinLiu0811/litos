#include "system.h"
#include "lsh.h"
#include "uorb.h"
#include "string.h"
#include "hrtimer.h"
#include "manual.h"

struct flight_mode_s *flight_mode_supported[CONTROL_FLIGHTMODE_NUM_MAX];
struct flight_mode_s *flight_mode_current;
struct flight_mode_s *flight_mode_last;
struct controller_mode_s     flight_mode_controller_mode;
struct controller_setpoint_s flight_mode_setpoint;
struct flight_mode_data_s    flight_mode_data;

struct system_status_s    system_status;

orb_topic_t control_setpoint_id ;
orb_topic_t control_mode_id;
orb_topic_t system_status_id;

orb_id_t  flight_mode_manual_id;
orb_id_t  flight_mode_att_id;


int flightmode_register(struct flight_mode_s *mode,char *name)
{
    int ret = -1;
    int i;
    int name_len;

    name_len = strlen(name);

    if(name_len > LT_MAX_OBJ_NAME_LEN){
        return -2;
    }

    for(i = 0;i < CONTROL_FLIGHTMODE_NUM_MAX; i++){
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

    for(i = 0;i < CONTROL_FLIGHTMODE_NUM_MAX; i++){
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

	if(flight_mode_current != NULL){
        if(strncmp(mode_name,flight_mode_current->name,new_name_len) == 0){
            return -2;
        }
    }

    for(i = 0;i < CONTROL_FLIGHTMODE_NUM_MAX; i++){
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
        return -3;
    }
    if(new_mode->init == NULL){
        return -4;
    }
    
    ret = new_mode->init();
    if(ret != 0){
        return -5;
    }
    
    if(new_mode->enter == NULL || new_mode->update == NULL){
        return -6;
    }
    
    ret = new_mode->enter();
    if(ret != 0){
        return -7;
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
    
    return 0;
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

void flightmode_update_data(void)
{
    orb_copy(flight_mode_att_id,&flight_mode_data.att,sizeof(flight_mode_data.att),0);
    orb_copy(flight_mode_manual_id,&flight_mode_data.manual,sizeof(flight_mode_data.manual),0);
}


void stop_mode_register(void);
void attitude_mode_register(void);


void system_flightmode_init(void)
{
    control_setpoint_id = orb_advertise("fmode_setpoint",sizeof(struct controller_setpoint_s));
    control_mode_id     = orb_advertise("control_mode",sizeof(struct controller_mode_s));
    
    flight_mode_manual_id = orb_subscribe("manual");
    flight_mode_att_id    = orb_subscribe("att");
    
    stop_mode_register();
    attitude_mode_register();
    
    flightmode_set("STOP");
}

void system_flightmode_update(float dt)   
{
    flightmode_update_data();
    if(flight_mode_current != NULL){
        if(flight_mode_current->update != NULL){
            flight_mode_current->update(dt);
            
            orb_publish(control_setpoint_id,&flight_mode_setpoint,sizeof(flight_mode_setpoint));
            
            orb_publish(control_mode_id,&flight_mode_controller_mode,sizeof(flight_mode_controller_mode));
        }
    }
}

enum manual_switch_pos_e mode_switch_last;
enum manual_switch_pos_e kill_switch_last;

void system_handle_manual(float dt)
{
    if(flight_mode_data.manual.mode_switch != mode_switch_last){
        if(flight_mode_data.manual.mode_switch == MANUAL_SWITCH_POS_ON){
            flightmode_set("ATTITUDE");
        }
        
        if(flight_mode_data.manual.mode_switch == MANUAL_SWITCH_POS_OFF){
            flightmode_set("STOP");
        }
        
        mode_switch_last = flight_mode_data.manual.mode_switch;
    }
    
    if(flight_mode_data.manual.kill_switch != kill_switch_last){
        if(flight_mode_data.manual.kill_switch == MANUAL_SWITCH_POS_ON){
            if(system_status.armed == false){
                system_status.armed = true;
                lsh_printf("[SYS]Armed\r\n");
            }
        }else{
            if(system_status.armed == true){
                system_status.armed = false;
                lsh_printf("[SYS]Disarmed by kill switch\r\n");
            }
        }
        kill_switch_last = flight_mode_data.manual.kill_switch;
    }
}



void system_thread(void *argv)
{
    uint64_t timestamp_last,now;
    float  dt;
    
    now = hrtimer_get_us();
    lt_msleep(20);
    
    
    kill_switch_last = MANUAL_SWITCH_POS_ON;
    mode_switch_last = MANUAL_SWITCH_POS_ON;
    
    system_flightmode_init();
    
    system_status_id = orb_advertise("system",sizeof(struct system_status_s));
    
    while(1){  
        now = hrtimer_get_us();
        dt  = (float)(now - timestamp_last) * 1e-6f;
        timestamp_last = now;
        
        system_flightmode_update(dt);
        system_handle_manual(dt);
        
        orb_publish(system_status_id,&system_status,sizeof(system_status));
        
        lt_msleep(20);
    }
}

void system_start(void)
{
    lt_thread_create(system_thread,(char *)"system",1024,NULL,20);
}

int system_main(int argc,char *argv[])
{
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("starting system\r\n");
        system_start();
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}

