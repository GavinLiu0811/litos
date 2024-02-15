#include "system.h"
#include "lsh.h"
#include "uorb.h"
#include "string.h"
#include "hrtimer.h"
#include "manual.h"
#include "attitude_estimator.h"
#include "flightmode_manager.h"
#include "events.h"
#include "vector.h"
#include "board.h"
#include "controller.h"
#include "imu.h"
#include "baro.h"
#include "device_types.h"

struct system_status_s       system_status;

struct attitude_s            sys_attitude;
struct manual_cmd_s          sys_manual_cmd;
struct controller_setpoint_s sys_setpoint;
struct imu_data_s            sys_imu;
struct baro_data_s           sys_baro;

struct land_detector_s       sys_land_detector;
bool   system_detect_land;


int       keys_fd = -1;
bool      sys_manual_ready = false;
orb_id_t  sys_pilink_command_id;

void system_land_detect_start(void)
{
	struct land_detector_param_s param;

	param.acc_z_threshold     = -20.0f;
	param.baro_vel_threshold  = -16.0f;
	param.thr_check_timeout   =   1.5f;
	param.thr_threshold       =   0.3f;
	param.vel_check_timeout   =   3.0f;
	param.vel_z_threshold     =   0.1f;
	
	land_detector_init(&sys_land_detector, &param, 20);

	system_status.land_status = LAND_STATUS_INAIR;
    system_detect_land = true;
}

void system_handle_manual(void)
{
    int eparam;

    if(event_recv("SwitchA",&eparam) != 0){
        if(system_status.armed == true){
            if(eparam == MANUAL_SWITCH_POS_ON){
                flightmode_set("POSCTL");
            }
            
            if(eparam == MANUAL_SWITCH_POS_MID){
                flightmode_set("ATTITUDE");
            }
            
            if(eparam == MANUAL_SWITCH_POS_OFF){
                flightmode_set("STOP");
            }
        }
        event_delete("SwitchA");
    }

    if(event_recv("SwitchB",&eparam) != 0){
        if(sys_manual_ready == false){
            if(eparam == MANUAL_SWITCH_POS_OFF){
                sys_manual_ready = true;
                flightmode_set("STOP");
            }
        }else{
            if(eparam == MANUAL_SWITCH_POS_ON){
                if(system_status.armed == false){
                    system_status.armed = true;
                    pilink_log_and_print("[SYS]Armed\r\n");
                    flightmode_set("STOP");
                }
            }else{
                if(system_status.armed == true){
                    system_status.armed = false;
                    pilink_log_and_print("[SYS]Disarmed by kill switch\r\n");
                }
            }
        }
        event_delete("SwitchB");
    }

    if(event_recv("SwitchD",&eparam) != 0){
        struct gpio_status_s gpios;
    
        if(sys_manual_cmd.channel[8] < -0.5f){
            gpios.pin = 1;
        }else if(sys_manual_cmd.channel[8] < 0.5){
            gpios.pin = 2;
        }else{
            gpios.pin = 3;
        }

        if(eparam == MANUAL_SWITCH_POS_ON){
            gpios.status = 0;
            lsh_printf("gpio pin:%2d  status %2d \r\n",gpios.pin, gpios.status);
            lt_dev_write(keys_fd,&gpios,sizeof(struct gpio_status_s),0);
        }else if(eparam == MANUAL_SWITCH_POS_OFF){
            gpios.status = 1;
            lsh_printf("gpio pin:%2d  status %2d \r\n",gpios.pin, gpios.status);
            lt_dev_write(keys_fd,&gpios,sizeof(struct gpio_status_s),0);
        }
        
        event_delete("SwitchD");
    }

    if(event_recv("DTCT_LAND",&eparam) != 0){
        system_land_detect_start();
        event_delete("DTCT_LAND");
    }
}


extern int reboot(int argc, char* argv[]);

void system_handle_command(void)
{
    struct pilink_pilot_command_s cmd;

    if(orb_copy(sys_pilink_command_id, &cmd, sizeof(struct pilink_pilot_command_s), 10) > 0){
        switch (cmd.cmd)
        {
        case PILINK_COMMAND_ARM:
            if(system_status.armed == false){
                system_status.armed = true;
                pilink_log_and_print("[SYS]Armed\r\n");
                flightmode_set("STOP");
            }
            break;

        case PILINK_COMMAND_DISARM:
            if(system_status.armed == true){
                system_status.armed = false;
                pilink_log_and_print("[SYS]Disarmed by pilink\r\n");
                flightmode_set("STOP");
            }
            break;

        case PILINK_COMMAND_TAKEOFF:
            if(system_status.armed == true){
                flightmode_set("TAKEOFF");
            }else{
                lsh_printf("[FMODE] Rejected to Takeoff, Arm first please\r\n");
            }
            break;

        case PILINK_COMMAND_LAND:
            if(system_status.armed == true){
                flightmode_set("LAND");
            }else{
                lsh_printf("[FMODE] Rejected to LAND, Arm first please\r\n");
            }
            
            break;

		case PILINK_COMMAND_AUTO:
            if(system_status.armed == true){
                flightmode_set("AUTO");
            }else{
                lsh_printf("[FMODE] Rejected to LAND, Arm first please\r\n");
            }
            
            break;

		case PILINK_COMMAND_POSCTL:
            if(system_status.armed == true){
                flightmode_set("POSCTL");
            }else{
                lsh_printf("[FMODE] Rejected to LAND, Arm first please\r\n");
            }
            
            break;

        case PILINK_COMMAND_REBOOT:

            reboot(0,NULL);
            
            break;
        
        default:
            lsh_printf("unsupport command\r\n");
            break;
        }
    }
}



void system_thread(void *argv)
{
    orb_topic_t sys_status_id;
    orb_id_t  sys_manual_id;
    orb_id_t  sys_attitude_id;
    orb_id_t  sys_setpoint_id;
    orb_id_t  sys_imu_id;
    orb_id_t  sys_baro_id;
    
    sys_status_id   = orb_advertise("system",sizeof(struct system_status_s));

    sys_pilink_command_id = orb_subscribe("PI_CMD");

    sys_manual_id   = orb_subscribe("manual");
    sys_attitude_id = orb_subscribe("attitude");
    sys_setpoint_id = orb_subscribe("setpoint");
    sys_imu_id      = orb_subscribe("imu");
    sys_baro_id     = orb_subscribe("baro");
    
    keys_fd   = lt_dev_open("keys", O_RDWR);

	system_status.armed = false;
	system_status.working_mode = STSTEM_WORKING_MODE_NORMAL;

    while(1){  
        if(orb_copy(sys_attitude_id,&sys_attitude,sizeof(sys_attitude),0) > 0){
            struct vector3f_s att_rp;

            att_rp = vector3f_init(sys_attitude.eulur.data[0],sys_attitude.eulur.data[1],0);

            if(vector3f_length(att_rp) > (85.f/57.29f)){
                if(system_status.armed){
                    system_status.armed = false;
                    lsh_printf("[SYS]Disarmed, attitude is out of control\r\n");
                }
            }
        }

        if(orb_copy(sys_manual_id,&sys_manual_cmd,sizeof(sys_manual_cmd),0) > 0){
            system_handle_manual();
        }

        system_handle_command();

        if(system_detect_land){
            if(orb_copy(sys_imu_id,&sys_imu,sizeof(sys_imu),0) > 0){
                land_detector_apply_acc(&sys_land_detector,sys_imu.acc.data[2]);
            }

            if(orb_copy(sys_baro_id,&sys_baro,sizeof(sys_baro),0) > 0){
                land_detector_apply_baro(&sys_land_detector,sys_baro.alt,sys_baro.vel);
            }

            if(orb_copy(sys_setpoint_id,&sys_setpoint,sizeof(sys_setpoint),0) > 0){
                land_detector_apply_thr(&sys_land_detector,sys_setpoint.force.data[2]);
            }

            land_detector_update(&sys_land_detector, 0.05f);

            system_status.land_status = sys_land_detector.land_status;
            system_status.land_reason = sys_land_detector.reason;
        }

        system_status.timestamp = hrtimer_get_us();
        orb_publish(sys_status_id,&system_status,sizeof(system_status));
        
        lt_msleep(50);
    }
}

void system_start(void)
{
    lt_thread_create(system_thread,(char *)"system",512,NULL,20);
}

int system_main(int argc, char *argv[])
{
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("starting system\r\n");
        system_start();
    }

	if(argc == 3){
        if(strcmp(argv[1],(char *)"set-mode") == 0){
            if(strcmp(argv[2],(char *)"hitl") == 0){
                system_status.working_mode = STSTEM_WORKING_MODE_HITL;
				lsh_printf("system set to HITL mode\r\n");
            }

            if(strcmp(argv[2],(char *)"normal") == 0){
                system_status.working_mode = STSTEM_WORKING_MODE_NORMAL;
				lsh_printf("system set to NORMAL mode\r\n");
            }
        }
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}
