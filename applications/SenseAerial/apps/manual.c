#include "manual.h"
#include "litos.h"
#include "uorb.h"
#include "lsh.h"
#include "hrtimer.h"
#include "string.h"
#include "serial.h"
#include "board.h"
#include "events.h"
#include "app_pilink.h"

typedef enum{
	SBUS_PARSER_STATUS_HEAD = 0,
	SBUS_PARSER_STATUS_DATA,
}sbus_parser_status_e;


struct  sbus_parser_s{
	uint16_t channel[16];
	int      buf[26];
	int      buf_wptr;
	sbus_parser_status_e status;
};

void sbus_parser_init(struct  sbus_parser_s *parser)
{
	parser->status = SBUS_PARSER_STATUS_HEAD;
	parser->buf_wptr = 0;
}

void sbus_parser_convert(struct  sbus_parser_s *parser)
{
	parser->channel[0]  = ((parser->buf[1]|parser->buf[2]<<8)                  & 0x07FF);
	parser->channel[1]  = ((parser->buf[2]>>3 |parser->buf[3]<<5)              & 0x07FF);
	parser->channel[2]  = ((parser->buf[3]>>6 |parser->buf[4]<<2 |parser->buf[5]<<10)  & 0x07FF);
	parser->channel[3]  = ((parser->buf[5]>>1 |parser->buf[6]<<7)              & 0x07FF);
	parser->channel[4]  = ((parser->buf[6]>>4 |parser->buf[7]<<4)              & 0x07FF);
	parser->channel[5]  = ((parser->buf[7]>>7 |parser->buf[8]<<1 |parser->buf[9]<<9)   & 0x07FF);
	parser->channel[6]  = ((parser->buf[9]>>2 |parser->buf[10]<<6)             & 0x07FF);
	parser->channel[7]  = ((parser->buf[10]>>5|parser->buf[11]<<3)             & 0x07FF);
	parser->channel[8]  = ((parser->buf[12]   |parser->buf[13]<<8)             & 0x07FF);
	parser->channel[9]  = ((parser->buf[13]>>3|parser->buf[14]<<5)             & 0x07FF);
	parser->channel[10] = ((parser->buf[14]>>6|parser->buf[15]<<2|parser->buf[16]<<10) & 0x07FF);
	parser->channel[11] = ((parser->buf[16]>>1|parser->buf[17]<<7)             & 0x07FF);
	parser->channel[12] = ((parser->buf[17]>>4|parser->buf[18]<<4)             & 0x07FF);
	parser->channel[13] = ((parser->buf[18]>>7|parser->buf[19]<<1|parser->buf[20]<<9)  & 0x07FF);
	parser->channel[14] = ((parser->buf[20]>>2|parser->buf[21]<<6)             & 0x07FF);
	parser->channel[15] = ((parser->buf[21]>>5|parser->buf[22]<<3)             & 0x07FF);
}

int sbus_parse_byte(struct  sbus_parser_s *parser, uint8_t ch)
{
	int ret = 0;
	
	switch(parser->status){
		case SBUS_PARSER_STATUS_HEAD:
			if(ch == 0x0f){
				parser->buf_wptr = 0;
				parser->buf[parser->buf_wptr++] = ch;
				parser->status = SBUS_PARSER_STATUS_DATA;
			}
			break;
		case SBUS_PARSER_STATUS_DATA:
			parser->buf[parser->buf_wptr++] = ch;
			if(parser->buf_wptr == 25 && ch == 0x00){
				sbus_parser_convert(parser);
                parser->status = SBUS_PARSER_STATUS_HEAD;
				ret = 1;
			}
            
            if(parser->buf_wptr > 25){
                parser->status = SBUS_PARSER_STATUS_HEAD;
            }
			break;
	};
	return ret;
}


void sbus_copy_data(struct  sbus_parser_s *parser,uint16_t *ch)
{
	int i;
	
	for(i = 0;i < 16;i++){
		ch[i] = parser->channel[i];
	}
}

void manual_thread(void *argv)
{
    int i,j;
    int sbus_fd;
    int ret;

    orb_topic_t manual_topic;
    uint8_t buf[64];
    struct sbus_parser_s sbus_parser;
    struct manual_cmd_s  manual;
    struct manual_cmd_s  manual_filtered;
    struct lt_serial_cfg_s cfg;
    float  manual_lost_timer = 0;
    
    uint16_t decoded[MANUAL_CHANNEL_NUM];

    sbus_fd = lt_dev_open(SBUS_DEVICE,O_RDONLY | LT_DEVICE_FLAG_INT_RX);
    
    if(sbus_fd > -1){
        pilink_log_and_print("sbus start\r\n");
        
        cfg.buad_rate = 100000;
        cfg.data_bits = DATA_BITS_8;
        cfg.parity    = PARITY_EVEN;
        cfg.stop_bits = STOP_BITS_2;
      
        lt_dev_ioctl(sbus_fd,LT_DEVICE_CTRL_CONFIG,&cfg);
            
        manual_topic = orb_advertise("manual",sizeof(struct manual_cmd_s));
        sbus_parser_init(&sbus_parser);
    }else{
        pilink_log_and_print("[SBUS]Can't open device\r\n");
    }

    for(j = 0; j < MANUAL_CHANNEL_NUM; j++){
        manual_filtered.channel[j] = 0.f;
    }

    manual.signal_valid = false;
    
    while(1){
        ret = lt_dev_read(sbus_fd,buf,64,0);

        if(ret > 0){
            /* parse sbus message */
            for(i = 0; i < ret; i++){
                if(sbus_parse_byte(&sbus_parser,buf[i]) > 0){

                    manual_lost_timer = 0;

                    sbus_copy_data(&sbus_parser,decoded);
                    
                    for(j = 0; j < MANUAL_CHANNEL_NUM; j++){ 
                        if(decoded[j] > SBUS_CHANNEL_VALUE_MAX){
                            decoded[j] = SBUS_CHANNEL_VALUE_MAX;
                        }else if(decoded[j] < SBUS_CHANNEL_VALUE_MIN){
                            decoded[j] = SBUS_CHANNEL_VALUE_MIN;
                        }
                        
                        float value = (float)(decoded[j] - SBUS_CHANNEL_VALUE_MIN);
                        
                        manual.channel[j] = value / (float)((SBUS_CHANNEL_VALUE_MAX - SBUS_CHANNEL_VALUE_MIN) / 2);
                        manual.channel[j] -= 1.0f;

                        manual_filtered.channel[j] += (manual.channel[j] - manual_filtered.channel[j]) * 0.05f;
                    }

                    for(j = 0; j < MANUAL_SWITCH_NUM;j++){
                        if(j + 4 < MANUAL_CHANNEL_NUM){
                            if(manual_filtered.channel[j+4] < -0.4f){
                                manual.switchs[j] = MANUAL_SWITCH_POS_OFF;
                            }else if(manual_filtered.channel[j+4] > 0.4f) {
                                manual.switchs[j] = MANUAL_SWITCH_POS_ON;
                            }else{
                                manual.switchs[j] = MANUAL_SWITCH_POS_MID;
                            }
                        }
                    }

                    if(manual.signal_valid == false){
                        bool do_manual_init = true;

                        for(j = 0; j < MANUAL_CHANNEL_NUM; j++){ 
                            if(fabs(manual.channel[j] - manual_filtered.channel[j]) > 0.01f){
                                do_manual_init = false;
                            }
                        }
                        if(do_manual_init){
                            for(j = 0; j < MANUAL_SWITCH_NUM;j++){
                                manual.switchs_last_status[j] = manual.switchs[j];
                            }
                            manual.signal_valid = true;
                            pilink_log_and_print("manual signal comfirmed\r\n");
                        }
                    }

                    if(manual.signal_valid){
                        for(j = 0; j < MANUAL_SWITCH_NUM;j++){
                            if(manual.switchs[j] != manual.switchs_last_status[j]){
                                int switch_event_param;
                                char switch_event_name[8] = "SwitchA";
                                
                                switch_event_name[8] = 0;
                                switch_event_name[6]+=j;
                                switch_event_param = manual.switchs[j];

                                event_send(switch_event_name,switch_event_param);
                                manual.switchs_last_status[j] = manual.switchs[j];
                            }
                        }
                    }
                    orb_publish(manual_topic,&manual,sizeof(manual));
                    manual.timestamp = hrtimer_get_us();
                    manual.valid_channles = 8;
                }
            }
        }

        manual_lost_timer += 0.02f;
        if(manual_lost_timer > 2.f){
            if(manual.signal_valid){
                manual.signal_valid = false;
                pilink_log_and_print("manual signal lost\r\n");
            }
        }

        lt_msleep(20);
    }
}

void manual_start(void)
{
    lt_thread_create(manual_thread,(char *)"manual",512,NULL,20);
}

int manual_main(int argc,char *argv[])
{
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("starting manual\r\n");
        manual_start();
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}
