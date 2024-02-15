#include "litos.h"
#include "lsh_cmd.h"
#include "string.h"
#include "device_types.h"
#include "uorb.h"
#include "board.h"
#include "kserver.h"
#include "stimer.h"
#include "param.h"

bool  run_radar = true;
bool  enable_radar_print = false;
bool  query_radar_param  = false;
tid_t radar_tid;

#define  RHANDLER_BUFFER_LENGTH 16

enum radar_status_e{
    RSTATUS_IDLE = 0,
    RSTATUS_V,
    RSTATUS_S,
    RSTATUS_D,
    RSTATUS_A,
};

struct radar_handler_s{
    enum radar_status_e status;
    
    unsigned short  wptr;
    float           sign;
    unsigned char   buf[RHANDLER_BUFFER_LENGTH];
    
};


int radar_handler_parse(struct radar_handler_s *handler,unsigned char ch)
{
    int ret = 0;
    switch(handler->status){
        case RSTATUS_IDLE:
            if(ch == 'V'){
                handler->status = RSTATUS_S;
                handler->wptr = 0;
            }
            break;
        case RSTATUS_S:
            if(ch == '+'){
                handler->status = RSTATUS_D;
                handler->sign = 1.0;
            }else if(ch == '-'){
                handler->status = RSTATUS_D;
                handler->sign = -1.0;
            }else{
                handler->status = RSTATUS_IDLE;
            }

            break;
        case RSTATUS_D:
            handler->buf[handler->wptr++] = ch;
            if(ch == 0x0D){
                handler->status = RSTATUS_A;
            }

            break;
        case RSTATUS_A:
            if(ch == 0x0A){
                ret = 1;
            }

            break;
        default:
            handler->status = RSTATUS_IDLE;
            break;
    };

    
    return ret;
}

int is_char_a_number(char c)
{
    if(c >= '0' && c <= '9'){
        return 1;
    }else{
        return 0;
    }
}

float radar_handler_get_vel(struct radar_handler_s *handler)
{
    float vel = -1000.f;
    if(handler->status != RSTATUS_A){
        return vel;
    }

    if(is_char_a_number(handler->buf[0])){
        vel = (handler->buf[0] - '0') * 100.f;
    }else{
        vel = -999.f;
    }

    if(is_char_a_number(handler->buf[1])){
        vel += (handler->buf[1] - '0') * 10.f;
    }else{
        vel = -998.f;
    }

    if(is_char_a_number(handler->buf[2])){
        vel += (handler->buf[2] - '0');
    }else{
        vel = -997.f;
    }

    if(is_char_a_number(handler->buf[4])){
        vel += (handler->buf[4] - '0') * 0.1f;
    }else{
        vel = -996.f;
    }

    handler->status = RSTATUS_IDLE;
    for(int i = 0; i < RHANDLER_BUFFER_LENGTH; i++){
        handler->buf[i] = 0;
    }

    return vel * handler->sign;
}

void radar_set_param(int dev, unsigned char min_vel, unsigned char ang, unsigned char sen)
{
    unsigned char buf[8] = {0x43,0x46,0x01,0x01,0x00,0x05,0x0d,0x0a};

    buf[3] = min_vel;
    buf[4] = ang;

    if(sen < 8){
        buf[5] = sen;
    }
    lt_dev_write(dev, buf, 8, 0);
}

void radar_set_dir(int dev, unsigned char dir, unsigned char odr, unsigned char unit)
{
    unsigned char buf[8] =  {0x43,0x46,0x02,0x00,0x00,0x00,0x0d,0x0a};

    if(dir < 0x03 ){
        buf[3] = dir;
    }

    buf[4] = odr;
    buf[5] = unit;
    lt_dev_write(dev, buf, 8, 0);
}

void radar_set_filter(int dev, unsigned char filter)
{
    unsigned char buf[8] = {0x43,0x46,0x03,0x00,0x00,0x00,0x0d,0x0a};

    if(filter < 0x71){
        buf[3] = filter;
    }

    lt_dev_write(dev, buf, 8, 0);
}


void radar_thread(void *argv)
{
    char buf[64];
    int radar_device = -1;
    struct param_update_s param_update;
    struct radar_handler_s radar_handler;
    
    radar_handler.status = RSTATUS_IDLE;

    radar_device = lt_dev_open("ttyS4",O_RDWR | LT_DEVICE_FLAG_INT_TX | LT_DEVICE_FLAG_INT_RX);
    if(radar_device > -1){
        struct lt_serial_cfg_s cfg = serial_default_cfg;

        cfg.buad_rate = 9600;
        lt_dev_ioctl(radar_device, LT_DEVICE_CTRL_CONFIG, &cfg);
        lsh_printf(" mmWavse radar opened\r\n");
        
    }else{
        lsh_printf("Can not open mmWave radar\r\n");
    }

    orb_topic_t radar_topic = orb_advertise("Radar", sizeof(struct mmWave_radar_report_s));
    orb_id_t param_id = orb_subscribe("param_update");

    param_set("RD_MIN_VEL", 5.f);
    param_set("RD_SENS", 7.f);
    param_set("RD_ODR", 0.f);
    param_set("RD_FILT", 2.f);
    param_set("RD_DIR", 0.f);
   
    while(run_radar){
        memset(buf, 0x00, 64);

        if(query_radar_param == false){
            int len = lt_dev_read(radar_device, buf, 64, 0);
            
            if(len > 0){
                for(int i = 0; i < len; i++){
                    if(radar_handler_parse(&radar_handler, buf[i]) > 0){
                        struct mmWave_radar_report_s vel_report;
                        vel_report.vel = radar_handler_get_vel(&radar_handler);
                        orb_publish(radar_topic, &vel_report, sizeof(vel_report));
                        if(enable_radar_print){
                            lsh_printf("[radar] vel is: %f\r\n", vel_report.vel);
                        }
                    }
                }
            }
        }else{
            memset(buf, 0x00, 64);
            buf[0] = 0x43; buf[1] = 0x46; buf[2] = 0x07;
            lt_dev_write(radar_device, buf, 13, 0);
            lt_msleep(1000);
            int len = lt_dev_read(radar_device, buf, 64, 0);
            lsh_printf("[Radar]params are: %s\r\n",buf);
            query_radar_param = false;
        }


        if(orb_copy(param_id, &param_update, sizeof(param_update), 0) > 0){
            float param_val1, param_val2;
            
            param_get("RD_MIN_VEL", &param_val1); 
            param_get("RD_SENS",    &param_val2); 
            radar_set_param(radar_device, (unsigned char)param_val1, 0x00, (unsigned char)param_val2);

            param_get("RD_ODR",  &param_val1); 
            param_get("RD_DIR",  &param_val2); 
            
            radar_set_dir(radar_device, (unsigned char)param_val2, (unsigned char)param_val1, 0x00);

            param_get("RD_FILT", &param_val1);
            radar_set_filter(radar_device, (unsigned char)param_val1);

            lsh_printf("[Radar] param updated\r\n");
        }

        lt_msleep(50);
    }

    lt_dev_close(radar_device);
    lt_thread_delete(radar_tid);
}

void radar_start(void)
{
    radar_tid = lt_thread_create(radar_thread,(char *)"radar",1024,NULL,17);
}

int radar_main(int argc,char *argv[])
{ 
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("start photo taking\r\n");
        run_radar = true;
        radar_start();
        return 0;
    }

    if(strcmp(argv[1],(char *)"stop") == 0){
        lsh_printf("stop photo taking\r\n");
        run_radar = false;
        return 0;
    }

    if(strcmp(argv[1],(char *)"enprint") == 0){
        enable_radar_print = true;
        return 0;
    }

    if(strcmp(argv[1],(char *)"deprint") == 0){
        lsh_printf("stop photo taking\r\n");
        enable_radar_print = false;
        return 0;
    }

    if(strcmp(argv[1],(char *)"query") == 0){
        query_radar_param = true;
        return 0;
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}
