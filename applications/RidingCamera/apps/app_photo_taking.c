#include "litos.h"
#include "lsh_cmd.h"
#include "string.h"
#include "device_types.h"
#include "uorb.h"
#include "board.h"
#include "kserver.h"
#include "stimer.h"
#include "param.h"
#include "pilink_camera.h"

bool exit_photo_taking;
tid_t photo_taking_tid;


int gpio_device;
struct gpio_info_s focus_pin;
struct gpio_info_s shutter_pin;
struct gpio_info_s flash1_pin;
struct gpio_info_s flash2_pin;
struct gpio_info_s dc_switch1_pin;
struct gpio_info_s dc_switch2_pin;
struct gpio_info_s fan_en_pin;

struct soft_timer_manager_s photo_taking_timer;

void set_shutter_pin(struct soft_timer_s *timer)
{
    focus_pin.status = 1;
    lt_dev_write(gpio_device, &focus_pin, sizeof(struct gpio_info_s), 0);
    lsh_printf("set shutter high\r\n");
}

void reset_shutter_pin(struct soft_timer_s *timer)
{
    focus_pin.status = 0;
    lt_dev_write(gpio_device, &focus_pin, sizeof(struct gpio_info_s), 0);
    lsh_printf("set shutter low\r\n");
}

void set_focus_pin(struct soft_timer_s *timer)
{
    focus_pin.status = 1;
    lt_dev_write(gpio_device, &focus_pin, sizeof(struct gpio_info_s), 0);
    lsh_printf("set focus high\r\n");
}

void reset_focus_pin(struct soft_timer_s *timer)
{
    focus_pin.status = 0;
    lt_dev_write(gpio_device, &focus_pin, sizeof(struct gpio_info_s), 0);
    lsh_printf("set focus low\r\n");
}

void set_flash_pin(struct soft_timer_s *timer)
{
    flash1_pin.status = 1;
    lt_dev_write(gpio_device, &flash1_pin, sizeof(struct gpio_info_s), 0);
    flash2_pin.status = 1;
    lt_dev_write(gpio_device, &flash2_pin, sizeof(struct gpio_info_s), 0);
    lsh_printf("set flash high\r\n");
}

void reset_flash_pin(struct soft_timer_s *timer)
{
    flash1_pin.status = 0;
    lt_dev_write(gpio_device, &flash1_pin, sizeof(struct gpio_info_s), 0);
    flash2_pin.status = 0;
    lt_dev_write(gpio_device, &flash2_pin, sizeof(struct gpio_info_s), 0);
    lsh_printf("set flash low\r\n");
}


void set_dc_switch1_pin(struct soft_timer_s *timer)
{
    dc_switch1_pin.status = 1;
    lt_dev_write(gpio_device, &dc_switch1_pin, sizeof(struct gpio_info_s), 0);
}

void reset_dc_switch1_pin(struct soft_timer_s *timer)
{
    dc_switch1_pin.status = 0;
    lt_dev_write(gpio_device, &dc_switch1_pin, sizeof(struct gpio_info_s), 0);
}

void set_dc_switch2_pin(struct soft_timer_s *timer)
{
    dc_switch2_pin.status = 1;
    lt_dev_write(gpio_device, &dc_switch2_pin, sizeof(struct gpio_info_s), 0);
}

void reset_dc_switch2_pin(struct soft_timer_s *timer)
{
    dc_switch2_pin.status = 0;
    lt_dev_write(gpio_device, &dc_switch2_pin, sizeof(struct gpio_info_s), 0);
}

void set_fan_pin(struct soft_timer_s *timer)
{
    fan_en_pin.status = 1;
    lt_dev_write(gpio_device, &fan_en_pin, sizeof(struct gpio_info_s), 0);
    lsh_printf("set fan high\r\n");
}

void reset_fan_pin(struct soft_timer_s *timer)
{
    fan_en_pin.status = 0;
    lt_dev_write(gpio_device, &fan_en_pin, sizeof(struct gpio_info_s), 0);
    lsh_printf("set fan low\r\n");
}

void photo_gpio_init(viod)
{
    focus_pin.pin      = 0;
    focus_pin.status   = 0;
    focus_pin.mode     = GPIO_MODE_OUTPUT;

    shutter_pin.pin    = 1;
    shutter_pin.status = 0;
    shutter_pin.mode   = GPIO_MODE_OUTPUT;

    flash1_pin.pin    = 2;
    flash1_pin.status = 0;
    flash1_pin.mode   = GPIO_MODE_OUTPUT;

    flash2_pin.pin    = 3;
    flash2_pin.status = 0;
    flash2_pin.mode   = GPIO_MODE_OUTPUT;

    /*for fan enable pin, 0 mean turn on the fan*/
    fan_en_pin.pin    = 4;
    fan_en_pin.status = 0;
    fan_en_pin.mode   = GPIO_MODE_OUTPUT;

    dc_switch1_pin.pin    = 8;
    dc_switch1_pin.status = 1;
    dc_switch1_pin.mode   = GPIO_MODE_OUTPUT;

    dc_switch2_pin.pin    = 9;
    dc_switch2_pin.status = 0;
    dc_switch2_pin.mode   = GPIO_MODE_OUTPUT;

    gpio_device = lt_dev_open("gpio",O_RDWR);
    if(gpio_device > -1){
        lsh_printf("app config gpio\r\n");
        lt_dev_ioctl(gpio_device, LT_DEVICE_CTRL_CONFIG, &focus_pin);
        lt_dev_ioctl(gpio_device, LT_DEVICE_CTRL_CONFIG, &shutter_pin);
        lt_dev_ioctl(gpio_device, LT_DEVICE_CTRL_CONFIG, &flash1_pin);
        lt_dev_ioctl(gpio_device, LT_DEVICE_CTRL_CONFIG, &flash2_pin);
        lt_dev_ioctl(gpio_device, LT_DEVICE_CTRL_CONFIG, &fan_en_pin);
        lt_dev_ioctl(gpio_device, LT_DEVICE_CTRL_CONFIG, &dc_switch1_pin);
        lt_dev_ioctl(gpio_device, LT_DEVICE_CTRL_CONFIG, &dc_switch2_pin);
    }else{
        lsh_printf("[PHOTO] Can not open device %s\r\n","gpio");
    }

}

void photo_taking_thread(void *argv)
{
    float param_val;
    struct param_update_s param_update;
    unsigned int ptimer = 0;

    soft_timer_manager_init(&photo_taking_timer);

    photo_gpio_init();

    param_set("SET_FOCUS", 5);
    param_set("RESET_FOCUS", 5);

    param_val = 2;
    param_set("SET_FLASH", param_val);
    int tid1 = soft_timer_manager_add_timer(&photo_taking_timer, "SET_FLASH", param_val, false, set_flash_pin);

    param_val = 3;
    param_set("SET_SHUTTER1", param_val);
    int tid2 = soft_timer_manager_add_timer(&photo_taking_timer, "SET_SHUTTER1", param_val, false, set_shutter_pin);

    param_val = 300;
    param_set("RESET_SHUTTER1", param_val);
    int tid3 = soft_timer_manager_add_timer(&photo_taking_timer, "RESET_SHUTTER1", param_val, false, reset_shutter_pin);

    param_val = 3000;
    param_set("SET_SHUTTER2", param_val);
    int tid4 = soft_timer_manager_add_timer(&photo_taking_timer, "SET_SHUTTER2", param_val, false, set_shutter_pin);

    param_val = 3300;
    param_set("RESET_SHUTTER2", param_val);
    int tid5 = soft_timer_manager_add_timer(&photo_taking_timer, "RESET_SHUTTER2", param_val, false, reset_shutter_pin);

    param_val = 100;
    param_set("RESET_FLASH", param_val);
    int tid6 = soft_timer_manager_add_timer(&photo_taking_timer, "RESET_FLASH", param_val, false, reset_flash_pin);

/*
    // use fan pin as a testing trigger sensor, signal should be connected while testing
    
    int tid7 = soft_timer_manager_add_timer(&photo_taking_timer, "SET_FAN", 40000, true, set_fan_pin);
    int tid8 = soft_timer_manager_add_timer(&photo_taking_timer, "RESET_FAN", 40000, true, reset_fan_pin);

    soft_timer_manager_start_timer(&photo_taking_timer, tid7, 0);
    soft_timer_manager_start_timer(&photo_taking_timer, tid8, 300);
*/
    
    orb_id_t laser_id = orb_subscribe("laser trigger");
    orb_id_t param_id = orb_subscribe("param_update");
    orb_id_t radar_id = orb_subscribe("Radar");
    orb_id_t cmd_id   = orb_subscribe("CAM_CMD");

    orb_topic_t trigger_topic = orb_advertise("Trigger_info", sizeof(int));

    unsigned delay_counter = 1000;

    unsigned int trigger_counter = 0;
    
    int triggerd = 0;

    float param_trigger_threshold = 15.f;
    param_set("Trigger_th", param_trigger_threshold);

    while(!exit_photo_taking){

        int laser_number = 0;

        if(orb_copy(laser_id, &laser_number, sizeof(int), 0) > 0){
            lsh_printf("[Photo]laser received:%d\r\n", laser_number);
            triggerd = laser_number; 
        }

        struct mmWave_radar_report_s radar;
        if(orb_copy(radar_id, &radar, sizeof(radar), 0) > 0){
            if(radar.vel > param_trigger_threshold || radar.vel < -param_trigger_threshold ){
                triggerd = 5; 
            }
        }

        if(triggerd){
            if(delay_counter == 0){
                delay_counter = 5000;
                
                orb_publish(trigger_topic, &triggerd, sizeof(triggerd));

                lsh_printf("                 [Photo]Trigger counter is :%d\r\n", trigger_counter++);
                soft_timer_manager_start_timer(&photo_taking_timer, tid1, 0);
                soft_timer_manager_start_timer(&photo_taking_timer, tid2, 0);
                soft_timer_manager_start_timer(&photo_taking_timer, tid3, 0);
                soft_timer_manager_start_timer(&photo_taking_timer, tid4, 0);
                soft_timer_manager_start_timer(&photo_taking_timer, tid5, 0);
                soft_timer_manager_start_timer(&photo_taking_timer, tid6, 0);
            }   
            triggerd = 0;
        } 
        if(delay_counter > 0){
            delay_counter--;
        }

        if(orb_copy(param_id, &param_update, sizeof(param_update), 0) > 0){
            param_get("SET_FLASH",&param_val); 
            soft_timer_manager_set_period(&photo_taking_timer, tid1, (unsigned int)param_val);
            param_get("SET_SHUTTER1",&param_val); 
            soft_timer_manager_set_period(&photo_taking_timer, tid2, (unsigned int)param_val);
            param_get("RESET_SHUTTER1",&param_val); 
            soft_timer_manager_set_period(&photo_taking_timer, tid3, (unsigned int)param_val);
            param_get("SET_SHUTTER2",&param_val); 
            soft_timer_manager_set_period(&photo_taking_timer, tid4, (unsigned int)param_val);
            param_get("RESET_SHUTTER2",&param_val); 
            soft_timer_manager_set_period(&photo_taking_timer, tid5, (unsigned int)param_val);
            param_get("RESET_FLASH",&param_val); 
            soft_timer_manager_set_period(&photo_taking_timer, tid6, (unsigned int)param_val);

            param_get("Trigger_th",&param_trigger_threshold); 

            lsh_printf("[Photo] param updated\r\n");
        }

        struct pilink_camera_cmd_s cmd;
        if(orb_copy(cmd_id, &cmd, sizeof(cmd), 0) > 0){

            lsh_printf("[Photo] cmd received\r\n");

            if(cmd.command == PILINK_CAMERA_COMMAND_TAKE){
                if(cmd.param[0] == 1){
                    set_shutter_pin(NULL);
                }else if(cmd.param[0] == 2){
                    reset_shutter_pin(NULL);
                }else{
                    // ON and OFF
                }   
            }
            
            if(cmd.command == PILINK_CAMERA_COMMAND_FOCUS){
                if(cmd.param[0] == 0){ 
                    // ON and OFF
                }else if(cmd.param[0] == 1){
                    set_focus_pin(NULL);
                }else if(cmd.param[0] == 2){
                    reset_focus_pin(NULL);
                }
            }
            
            if(cmd.command == PILINK_CAMERA_COMMAND_SWITCH){
                if(cmd.param[0] == 1){ 
                    if(cmd.param[1] == 0x12340000){
                        reset_dc_switch1_pin(NULL);
                    }
                    
                    if(cmd.param[1] == 0x12341111){
                        set_dc_switch1_pin(NULL);
                    }  
                }else if(cmd.param[0] == 2){
                    if(cmd.param[1] == 0x12340000){
                        reset_dc_switch2_pin(NULL);
                    }
                    
                    if(cmd.param[1] == 0x12341111){
                        set_dc_switch2_pin(NULL);
                    } 
                }
            }
            
            if(cmd.command == PILINK_CAMERA_COMMAND_FLASH){
                if(cmd.param[0] == 0){ 
                    /**/
                }else if(cmd.param[0] == 1){
                    set_flash_pin(NULL);
                }else if(cmd.param[0] == 2){
                    reset_flash_pin(NULL);
                }
            }
        }
        
        soft_timer_manager_run(&photo_taking_timer, ptimer++);
        lt_msleep(1);
    }

    lt_dev_close(gpio_device);
    lt_thread_delete(photo_taking_tid);
}

void photo_taking_start(void)
{
    photo_taking_tid = lt_thread_create(photo_taking_thread,(char *)"photo",1024,NULL,16);
}

int photo_taking_main(int argc,char *argv[])
{ 
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("start photo taking\r\n");
        exit_photo_taking = false;
        photo_taking_start();
        return 0;
    }

    if(strcmp(argv[1],(char *)"stop") == 0){
        lsh_printf("start photo taking\r\n");
        exit_photo_taking = true;
        return 0;
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}
