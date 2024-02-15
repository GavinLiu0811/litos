#include "litos.h"
#include "lsh_cmd.h"
#include "pilink_core.h"
#include "pilink_camera.h"
#include "device_types.h"
#include "string.h"
#include "serial.h"
#include "uorb.h"
#include "board.h"
#include "kserver.h"
#include "param.h"


#define PARAM_TIMING_VALUE_MAX   (30000)

struct pilink_handler_s pilink_handler;

void Send_Trigger(int uart_device,uint32_t source)
{
    unsigned char buf[64];
    struct pilink_camera_sensor_info_s sta;
    sta.timestamp = 0;
    sta.type    = PILINK_CAMERA_SENSOR_TYPE_TRIGGER;
    sta.value[0] = 0x0F;
    sta.value[1] = source;
    int msg_len = pilink_msg_pack(buf,0x01,PILINK_TYPE_CAM_SENSOR_INFO,(unsigned char *)&sta,sizeof(sta));
    lt_dev_write(uart_device, buf, msg_len, 0);
}

void Send_Brightness(int uart_device, unsigned short w, unsigned short r, unsigned short g, unsigned short b)
{
    unsigned char buf[64];
    struct pilink_camera_sensor_info_s bt;
    bt.timestamp = 0;
    bt.type  = PILINK_CAMERA_SENSOT_TYPE_BRIGHT;
    bt.value[0] = w;
    bt.value[1] = r;
    bt.value[2] = g;
    bt.value[3] = b;
    int msg_len = pilink_msg_pack(buf,0x01,PILINK_TYPE_CAM_SENSOR_INFO,(unsigned char *)&bt,sizeof(bt));
    lt_dev_write(uart_device, buf, msg_len, 0);
}

void Send_Temperature(int uart_device, float t)
{
    unsigned char buf[64];
    struct pilink_camera_sensor_info_s bt;
    int v = 1000 + (int)(t * 10.f);
    bt.timestamp = 0;
    bt.type  = PILINK_CAMERA_SENSOT_TYPE_TEMPERATURE;
    bt.value[0] = v;
    int msg_len = pilink_msg_pack(buf,0x01,PILINK_TYPE_CAM_SENSOR_INFO,(unsigned char *)&bt,sizeof(bt));
    lt_dev_write(uart_device, buf, msg_len, 0);
}

void Send_CMD_ACK(int uart_device, unsigned int type, unsigned int param)
{
    unsigned char buf[64];
    struct pilink_camera_ack_s ack;
    ack.type = type;
    ack.param = param;
    
    int msg_len = pilink_msg_pack(buf,0x01,PILINK_TYPE_CAM_ACK,(unsigned char *)&ack,sizeof(ack));
    lt_dev_write(uart_device, buf, msg_len, 0);
}

void pilink_thread(void *argv)
{
    int uart_device;
    char buf[256];

    lt_sleep(2);
    uart_device = lt_dev_open("ttyS6",O_RDWR | LT_DEVICE_FLAG_DMA_TX | LT_DEVICE_FLAG_DMA_RX);
    if(uart_device > -1){
        struct lt_serial_cfg_s cfg;

        cfg.buad_rate = 115200;
        cfg.data_bits = DATA_BITS_8;
        cfg.parity = PARITY_NONE;
        cfg.stop_bits = STOP_BITS_1;

        lt_dev_ioctl(uart_device, LT_DEVICE_CTRL_CONFIG, &cfg);
        lt_dev_ioctl(uart_device, LT_DEVICE_CTRL_FIFOFLUSH, NULL);
    }else{
        lsh_printf("[PILINK] Can not open device %s\r\n","ttyS1");
    }
    
    pilink_handler_init(&pilink_handler);

    orb_topic_t camera_cmd_id = orb_advertise("CAM_CMD", sizeof(struct pilink_camera_cmd_s));

    orb_id_t trigger_id = orb_subscribe("Trigger_info");
    orb_id_t temp_id    = orb_subscribe("temperature");
    orb_id_t brit_id    = orb_subscribe("brightness");
    orb_id_t radar_id   = orb_subscribe("Radar");
    
    while(1){
        int ret = lt_dev_read(uart_device, buf,256,0);
        if(ret > 0){
            for(int i = 0;i < ret;i++){
                int parse_result = pilink_handler_parse(&pilink_handler, buf[i]);
                if (parse_result > 0 ){
                    if(pilink_handler.type == PILINK_TYPE_CAM_CMD){
                        struct pilink_camera_cmd_s *cmd = (struct pilink_camera_cmd_s *)pilink_handler.buf;
                        
                        orb_publish(camera_cmd_id, cmd, sizeof(struct pilink_camera_cmd_s) );
                    }else if(pilink_handler.type == PILINK_TYPE_CAM_PARAM){
                        struct pilink_camera_params_s *params = (struct pilink_camera_params_s *)pilink_handler.buf;
                        if(params->param[0] < PARAM_TIMING_VALUE_MAX){
                            param_set("SET_SHUTTER1", (float)params->param[0]);
                        }
                        
                        if(params->param[1] < PARAM_TIMING_VALUE_MAX){
                            param_set("RESET_SHUTTER1", (float)params->param[1]);
                        }
                        
                        if(params->param[2] < PARAM_TIMING_VALUE_MAX){
                            param_set("SET_FLASH", (float)params->param[2]);
                        }
                        
                        if(params->param[3] < PARAM_TIMING_VALUE_MAX){
                            param_set("RESET_FLASH", (float)params->param[3]);
                        }
                        
                        if(params->param[4] < PARAM_TIMING_VALUE_MAX){
                            param_set("Send_Trigger", (float)params->param[4]);
                        }
                        
                        if(params->param[5] < PARAM_TIMING_VALUE_MAX){
                            param_set("SET_FOCUS", (float)params->param[5]);
                        }
                        
                        if(params->param[6] < PARAM_TIMING_VALUE_MAX){
                            param_set("RESET_FOCUS", (float)params->param[6]);
                        }
                        
                        if(params->param[7] < PARAM_TIMING_VALUE_MAX){
                            param_set("SET_SHUTTER2", (float)params->param[7]);
                        }
                        
                        if(params->param[8] < PARAM_TIMING_VALUE_MAX){
                            param_set("RESET_SHUTTER2", (float)params->param[8]);
                        }

                        lsh_printf("[PILINK]param received\r\n");
                    }
                    
                    Send_CMD_ACK(uart_device, pilink_handler.type,0);
                }else if(parse_result < 0){
                    lsh_printf("parse error:%d\r\n",parse_result);
                }
            }
        }

        int trigger_source;
        if(orb_copy(trigger_id, &trigger_source, sizeof(trigger_source), 0) > 0){
            Send_Trigger(uart_device, (unsigned int)trigger_source);
        }

        struct temperature_report_s temp;
        if(orb_copy(temp_id, &temp, sizeof(temp), 0) > 0){
            Send_Temperature(uart_device, temp.temperature);
        }

        struct brightness_report_s brit;
        if(orb_copy(brit_id, &brit, sizeof(brit), 0) > 0){
            Send_Brightness(uart_device, brit.b[3], brit.b[0], brit.b[1], brit.b[2]);
        }

        lt_msleep(10);
    }
}

void pilink_start(void)
{
    lt_thread_create(pilink_thread,(char *)"pilink",1024,NULL,16);
}

int pilink_main(int argc,char *argv[])
{ 
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("start pilink on ttyS3\r\n");
        pilink_start();
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}
