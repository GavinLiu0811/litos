#include "system.h"
#include "lsh.h"
#include "uorb.h"
#include "string.h"
#include "hrtimer.h"
#include "manual.h"
#include "flightmode_manager.h"

struct system_status_s    system_status;

enum manual_switch_pos_e mode_switch_last;
enum manual_switch_pos_e kill_switch_last;

struct manual_cmd_s sys_manual_cmd;

void system_handle_manual(void)
{
    if(sys_manual_cmd.mode_switch != mode_switch_last){
        if(sys_manual_cmd.mode_switch == MANUAL_SWITCH_POS_ON){
            flightmode_set("ALTHOLD");
        }
        
        if(sys_manual_cmd.mode_switch == MANUAL_SWITCH_POS_MID){
            flightmode_set("ATTITUDE");
        }
        
        if(sys_manual_cmd.mode_switch == MANUAL_SWITCH_POS_OFF){
            flightmode_set("STOP");
        }
        
        mode_switch_last = sys_manual_cmd.mode_switch;
    }
    
    if(sys_manual_cmd.kill_switch != kill_switch_last){
        if(sys_manual_cmd.kill_switch == MANUAL_SWITCH_POS_ON){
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
        kill_switch_last = sys_manual_cmd.kill_switch;
    }
}



void system_thread(void *argv)
{
    
    orb_topic_t sys_status_id;
    orb_id_t  sys_manual_id;
    
    kill_switch_last = MANUAL_SWITCH_POS_ON;
    mode_switch_last = MANUAL_SWITCH_POS_ON;
    
    
    sys_status_id = orb_advertise("system",sizeof(struct system_status_s));
    
    sys_manual_id = orb_subscribe("manual");
    
    while(1){  
        if(orb_copy(sys_manual_id,&sys_manual_cmd,sizeof(sys_manual_cmd),0) > 0){
            system_handle_manual();
        }
        
        orb_publish(sys_status_id,&system_status,sizeof(system_status));
        
        lt_msleep(50);
    }
}

void system_start(void)
{
    lt_thread_create(system_thread,(char *)"system",256,NULL,20);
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

