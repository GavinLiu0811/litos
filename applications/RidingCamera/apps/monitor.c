#include "device_types.h"
#include "monitor.h"

#include "uorb.h"
#include "string.h"
#include "hrtimer.h"
#include "lsh.h"
#include "stm32f4xx_ll_tim.h"


struct led_status_s{
    struct rgb_color_s color;
    float  time;
};

struct led_player_s{
    struct led_status_s *queue;
    int queue_length;
    int current_index;
    float timer;
};


void led_player_init(struct led_player_s *player,struct led_status_s *queue,  int length)
{
    player->queue = queue;
    player->queue_length = length;
    player->current_index = 0;
    player->timer = 0;
}

struct rgb_color_s led_player_update(struct led_player_s *player, float dt)
{
    struct rgb_color_s ret = {0,0,0};

    if((player->queue + player->current_index) != NULL){
        ret = player->queue[player->current_index].color;
        player->timer += dt;
        if(player->timer > player->queue[player->current_index].time){
            player->timer = 0;
            player->current_index++;
            if(player->current_index >= player->queue_length){
                player->current_index = 0;
            }
        }
    }else{
        player->current_index = 0;
    }

    return ret;
}


struct led_status_s led_queue_normal[4] = {
    {{0,255,0},0.05},
    {{0,  0,0},0.1},
    {{0,255,0},0.05},
    {{0,  0,0},1.5},
};



struct led_status_s led_queue_posmode[4] = {
    {{0,0,255},0.05},
    {{0,  0,0},0.1},
    {{0,0,255},0.05},
    {{0,  0,0},1.5},
};

struct led_status_s led_queue_abnormal[4] = {
    {{255,0,0},0.07},
    {{0,  0,0},0.07},
    {{255,0,0},0.07},
    {{0,  0,0},0.07},
};

struct led_player_s rgbled_player;


void monitor_thread(void *argv)
{
    int rgbled_fd;

    struct rgb_color_s curr_color = {0};

    rgbled_fd = lt_dev_open("rgbled",O_RDWR);
    

    if(rgbled_fd < 0){
        lsh_printf("[MONITOR]can't open led(%d)\r\n",rgbled_fd);
    }else{
        led_player_init(&rgbled_player,&led_queue_normal,sizeof(led_queue_normal) / sizeof(led_queue_normal[0]));
    }
    
    while(1){

        curr_color = led_player_update(&rgbled_player,0.01f);
        lt_dev_write(rgbled_fd,&curr_color,sizeof(curr_color),0);
        
        lt_msleep(10);  
    }
}

void monitor_start(void)
{
    lt_thread_create(monitor_thread,(char *)"monitor",512,NULL,10);
}

int monitor_main(int argc,char *argv[])
{
    int i;
    bool  cmd_execed = false;

    if(argc == 2){
        if(strcmp(argv[1],(char *)"start") == 0){
            lsh_printf("start monitor\r\n");
            monitor_start();
            cmd_execed = true;
        }
    }

    if(!cmd_execed){
        lsh_printf("manual: unsupport args\r\n");
    }
    return 0;
}
