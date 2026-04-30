#include "device_types.h"
#include "monitor.h"
#include "imu.h"
#include "uorb.h"
#include "string.h"
#include "lsh.h"
#include "attitude_estimator.h"
#include "hrtimer.h"
#include "manual.h"
#include "baro.h"
#include "mag.h"
#include "gps.h"
#include "inav.h"

static struct imu_data_s   mnt_imu;
static struct attitude_s   mnt_att;
static struct baro_data_s  mnt_baro;
static struct mag_data_s   mnt_mag;
static struct manual_cmd_s mnt_manual;
static struct gps_info_s   mnt_gps;
static struct inav_local_pos_s   mnt_local_pos;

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


static void led_player_init(struct led_player_s *player, struct led_status_s *queue,  int length)
{
    player->queue = queue;
    player->queue_length = length;
    player->current_index = 0;
    player->timer = 0;
}

static struct rgb_color_s led_player_update(struct led_player_s *player, float dt)
{
    struct rgb_color_s ret = {0,0,0};

    if((player->queue + player->current_index) != NULL){  // cppcheck-suppress misra-c2012-18.4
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


static struct led_status_s led_queue_normal[4] = {  // cppcheck-suppress misra-c2012-8.9
    {{0,255,0},0.05},
    {{0,  0,0},0.1},
    {{0,255,0},0.05},
    {{0,  0,0},1.5},
};



static struct led_status_s led_queue_posmode[4] = {
    {{0,0,255},0.05},
    {{0,  0,0},0.1},
    {{0,0,255},0.05},
    {{0,  0,0},1.5},
};

static struct led_status_s led_queue_abnormal[4] = {
    {{255,0,0},0.07},
    {{0,  0,0},0.07},
    {{255,0,0},0.07},
    {{0,  0,0},0.07},
};

static struct led_player_s rgbled_player;  // cppcheck-suppress misra-c2012-8.9


static void monitor_thread(void *argv)
{
    (void)argv;
    orb_id_t imu_id;
    orb_id_t att_id;
    orb_id_t baro_id;
    orb_id_t mag_id;
    orb_id_t manual_id;
    orb_id_t gps_id;
    orb_id_t local_pos_id;

    struct rgb_color_s curr_color = {0};
    
    char imu_name_m[] = "imu";  // cppcheck-suppress misra-c2012-7.4
    imu_id    = orb_subscribe(imu_name_m);
    char att_name_m[] = "attitude";  // cppcheck-suppress misra-c2012-7.4
    att_id    = orb_subscribe(att_name_m);
    char mag_name_m[] = "mag";  // cppcheck-suppress misra-c2012-7.4
    mag_id    = orb_subscribe(mag_name_m);
    char baro_name_m[] = "baro";  // cppcheck-suppress misra-c2012-7.4
    baro_id   = orb_subscribe(baro_name_m);
    char manual_name_m[] = "manual";  // cppcheck-suppress misra-c2012-7.4
    manual_id = orb_subscribe(manual_name_m);
    char gps_name_m[] = "gps";  // cppcheck-suppress misra-c2012-7.4
    gps_id    = orb_subscribe(gps_name_m);
    char local_pos_name_m[] = "local_pos";  // cppcheck-suppress misra-c2012-7.4
    local_pos_id    = orb_subscribe(local_pos_name_m);

    int gpio_dev = vfs_open("/dev/gpio",O_RDWR);
    struct gpio_info_s ledr_info = {.port = GPIO_PORT_E, .pin = 13, .status = 1, .mode = LT_GPIO_MODE_OUTPUT};
    struct gpio_info_s ledg_info = {.port = GPIO_PORT_E, .pin = 14, .status = 1, .mode = LT_GPIO_MODE_OUTPUT};
    struct gpio_info_s ledb_info = {.port = GPIO_PORT_E, .pin = 15, .status = 1, .mode = LT_GPIO_MODE_OUTPUT};
    
    

    if(gpio_dev < 0){
        lsh_printf("[MONITOR]can't open gpio(%d)\r\n",gpio_dev);
    }else{
        led_player_init(&rgbled_player, led_queue_normal, sizeof(led_queue_normal) / sizeof(led_queue_normal[0]));
        (void)vfs_ioctl(gpio_dev,LT_DEVICE_CTRL_CONFIG,&ledr_info);
        (void)vfs_ioctl(gpio_dev,LT_DEVICE_CTRL_CONFIG,&ledg_info);
        (void)vfs_ioctl(gpio_dev,LT_DEVICE_CTRL_CONFIG,&ledb_info);
    }
    
    while(1){
        (void)orb_copy(imu_id,&mnt_imu,sizeof(mnt_imu),0);
        (void)orb_copy(att_id,&mnt_att,sizeof(mnt_att),0);
        (void)orb_copy(mag_id,&mnt_mag,sizeof(mnt_mag),0);
        (void)orb_copy(baro_id,&mnt_baro,sizeof(mnt_baro),0);
        (void)orb_copy(manual_id,&mnt_manual,sizeof(mnt_manual),0);
        (void)orb_copy(gps_id,&mnt_gps, sizeof(mnt_gps),0);
        (void)orb_copy(local_pos_id,&mnt_local_pos, sizeof(mnt_local_pos),0);

        curr_color = led_player_update(&rgbled_player,0.01f);
        ledr_info.status = ((curr_color.red   == 0) ? 1 : 0);  // cppcheck-suppress misra-c2012-10.4
        ledg_info.status = ((curr_color.green == 0) ? 1 : 0);  // cppcheck-suppress misra-c2012-10.4
        ledb_info.status = ((curr_color.blue  == 0) ? 1 : 0);  // cppcheck-suppress misra-c2012-10.4

        (void)vfs_write(gpio_dev, &ledr_info, sizeof(ledr_info));
        (void)vfs_write(gpio_dev, &ledg_info, sizeof(ledg_info));
        (void)vfs_write(gpio_dev, &ledb_info, sizeof(ledb_info));
        
        lt_msleep(10);   
    }
}

void monitor_start(void)
{
    (void)lt_thread_create(monitor_thread,(char *)"monitor",512,NULL,10);  // cppcheck-suppress misra-c2012-11.8
}

int monitor_main(int argc,char *argv[])  // cppcheck-suppress misra-c2012-8.7
{
    int i;
    bool  cmd_execed = false;

    if(argc == 2){
        if(strcmp(argv[1],(char *)"start") == 0){  // cppcheck-suppress misra-c2012-11.8  // cppcheck-suppress misra-c2012-7.4
            lsh_printf("start monitor\r\n");
            monitor_start();
            cmd_execed = true;
        }
    }
    
    if(argc == 3){
        if(strcmp(argv[1],"show") == 0){
            if(strcmp(argv[2],"imu") == 0){
                
                for(i = 0;i < 100;i++){
                    lsh_printf("acc:%10.3f,%10.3f,%10.3f gyro:%10.6f,%10.6f,%10.6f\r\n",\
                            mnt_imu.acc.data[0],mnt_imu.acc.data[1],mnt_imu.acc.data[2],\
                            mnt_imu.gyro.data[0],mnt_imu.gyro.data[1],mnt_imu.gyro.data[2]);
                    lt_msleep(100);
                }
                
                lsh_printf("timestamp:%d   tempareture:%6.2fC\r\n", (uint32_t)(mnt_imu.timestamp / 1000), mnt_imu.temperature);  // cppcheck-suppress misra-c2012-10.4

                cmd_execed = true;
            }

            if(strcmp(argv[2],"pos") == 0){
                
                for(i = 0;i < 100;i++){
                    lsh_printf("pos:%10.3f,%10.3f,%10.3f vel:%8.3f,%8.3f,%8.3f\r\n",\
                            mnt_local_pos.pos.data[0],mnt_local_pos.pos.data[1],mnt_local_pos.pos.data[2],\
                            mnt_local_pos.vel.data[0],mnt_local_pos.vel.data[1],mnt_local_pos.vel.data[2]);
                    lt_msleep(100);
                }

                cmd_execed = true;
            }
            
            if(strcmp(argv[2],"att") == 0){
                for(i = 0;i < 100;i++){    
                    lsh_printf("att:%10.3f,%10.3f,%10.3f\r\n",mnt_att.eulur.data[0] * 57.3f,mnt_att.eulur.data[1] * 57.3f,mnt_att.eulur.data[2] * 57.3f);
                    lt_msleep(100);
                }
                cmd_execed = true;
            }
            
            if(strcmp(argv[2],"mag") == 0){
                
                for(i = 0;i < 100;i++){
                    lsh_printf("mag:%10.3f,%10.3f,%10.3f\r\n",mnt_mag.caled.data[0],mnt_mag.caled.data[1],mnt_mag.caled.data[2]);
                    lt_msleep(100);
                }
                cmd_execed = true;
            }
            
            
            if(strcmp(argv[2],"baro") == 0){
                
                for(i = 0;i < 100;i++){
                    lsh_printf("baro: pressure:%10.3f,   alt: %10.3f, temperature:%5.1f\r\n",mnt_baro.pressure,mnt_baro.alt,mnt_baro.temperature);
                    lt_msleep(100);
                }
                cmd_execed = true;
            }

            if(strcmp(argv[2],"gps") == 0){
                lsh_printf("GPS info:\r\n");
                lsh_printf("FixedType:%1d, satelites: %2d, eph:%10.3f, epv:%10.3f\r\n",mnt_gps.fix_type,mnt_gps.satellites_used,mnt_gps.eph,mnt_gps.epv);
                lsh_printf("lat:%f, lon:%f, alt:%8d\r\n",(float)mnt_gps.lat,(float)mnt_gps.lon,mnt_gps.alt);
                lsh_printf("vel ned: %7.3f  %7.3f  %7.3f\r\n",mnt_gps.vel_n_m_s,mnt_gps.vel_e_m_s,mnt_gps.vel_d_m_s);
                lsh_printf("timestamp:%d ms\r\n",(uint32_t)(mnt_gps.timestamp / 1000));  // cppcheck-suppress misra-c2012-10.4
                cmd_execed = true;
            }
            
            if(strcmp(argv[2],"time") == 0){
                lsh_printf("time from boot: %d s\r\n",(uint32_t)(hrtimer_get_us() / 1000000));  // cppcheck-suppress misra-c2012-10.4
                cmd_execed = true;
            }
            
            if(strcmp(argv[2],"manual") == 0){
                if(mnt_manual.valid_channles > 16){  // cppcheck-suppress misra-c2012-10.4
                    mnt_manual.valid_channles = 16;
                }
                lsh_printf("manual:  valid channel num is  %d \r\n",mnt_manual.valid_channles);
                for(i = 0;i < mnt_manual.valid_channles;i++){  // cppcheck-suppress misra-c2012-10.4
                    lsh_printf("    channel %d is %6.3f\r\n",i,mnt_manual.channel[i]);
                }
                
                cmd_execed = true;
            }
        }
    }

    if(!cmd_execed){
        lsh_printf("manual: unsupport args\r\n");
    }
    return 0;
}
