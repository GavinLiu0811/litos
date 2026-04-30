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
#include "mathlib.h"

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

static void sbus_parser_init(struct  sbus_parser_s *parser)
{
	parser->status = SBUS_PARSER_STATUS_HEAD;
	parser->buf_wptr = 0;
}

static void sbus_parser_convert(struct  sbus_parser_s *parser)
{
	/* cppcheck-suppress misra-c2012-10.1 */
	/* cppcheck-suppress misra-c2012-10.4 */
	/* cppcheck-suppress misra-c2012-12.1 */
	parser->channel[0]  = (uint16_t)(((parser->buf[1]|parser->buf[2]<<8)                  & 0x07FFU));
	/* cppcheck-suppress misra-c2012-10.1 */
	/* cppcheck-suppress misra-c2012-10.4 */
	/* cppcheck-suppress misra-c2012-12.1 */
	parser->channel[1]  = (uint16_t)(((parser->buf[2]>>3 |parser->buf[3]<<5)              & 0x07FFU));
	/* cppcheck-suppress misra-c2012-10.1 */
	/* cppcheck-suppress misra-c2012-10.4 */
	/* cppcheck-suppress misra-c2012-12.1 */
	parser->channel[2]  = (uint16_t)(((parser->buf[3]>>6 |parser->buf[4]<<2 |parser->buf[5]<<10)  & 0x07FFU));
	/* cppcheck-suppress misra-c2012-10.1 */
	/* cppcheck-suppress misra-c2012-10.4 */
	/* cppcheck-suppress misra-c2012-12.1 */
	parser->channel[3]  = (uint16_t)(((parser->buf[5]>>1 |parser->buf[6]<<7)              & 0x07FFU));
	/* cppcheck-suppress misra-c2012-10.1 */
	/* cppcheck-suppress misra-c2012-10.4 */
	/* cppcheck-suppress misra-c2012-12.1 */
	parser->channel[4]  = (uint16_t)(((parser->buf[6]>>4 |parser->buf[7]<<4)              & 0x07FFU));
	/* cppcheck-suppress misra-c2012-10.1 */
	/* cppcheck-suppress misra-c2012-10.4 */
	/* cppcheck-suppress misra-c2012-12.1 */
	parser->channel[5]  = (uint16_t)(((parser->buf[7]>>7 |parser->buf[8]<<1 |parser->buf[9]<<9)   & 0x07FFU));
	/* cppcheck-suppress misra-c2012-10.1 */
	/* cppcheck-suppress misra-c2012-10.4 */
	/* cppcheck-suppress misra-c2012-12.1 */
	parser->channel[6]  = (uint16_t)(((parser->buf[9]>>2 |parser->buf[10]<<6)             & 0x07FFU));
	/* cppcheck-suppress misra-c2012-10.1 */
	/* cppcheck-suppress misra-c2012-10.4 */
	/* cppcheck-suppress misra-c2012-12.1 */
	parser->channel[7]  = (uint16_t)(((parser->buf[10]>>5|parser->buf[11]<<3)             & 0x07FFU));
	/* cppcheck-suppress misra-c2012-10.1 */
	/* cppcheck-suppress misra-c2012-10.4 */
	/* cppcheck-suppress misra-c2012-12.1 */
	parser->channel[8]  = (uint16_t)(((parser->buf[12]   |parser->buf[13]<<8)             & 0x07FFU));
	/* cppcheck-suppress misra-c2012-10.1 */
	/* cppcheck-suppress misra-c2012-10.4 */
	/* cppcheck-suppress misra-c2012-12.1 */
	parser->channel[9]  = (uint16_t)(((parser->buf[13]>>3|parser->buf[14]<<5)             & 0x07FFU));
	/* cppcheck-suppress misra-c2012-10.1 */
	/* cppcheck-suppress misra-c2012-10.4 */
	/* cppcheck-suppress misra-c2012-12.1 */
	parser->channel[10] = (uint16_t)(((parser->buf[14]>>6|parser->buf[15]<<2|parser->buf[16]<<10) & 0x07FFU));
	/* cppcheck-suppress misra-c2012-10.1 */
	/* cppcheck-suppress misra-c2012-10.4 */
	/* cppcheck-suppress misra-c2012-12.1 */
	parser->channel[11] = (uint16_t)(((parser->buf[16]>>1|parser->buf[17]<<7)             & 0x07FFU));
	/* cppcheck-suppress misra-c2012-10.1 */
	/* cppcheck-suppress misra-c2012-10.4 */
	/* cppcheck-suppress misra-c2012-12.1 */
	parser->channel[12] = (uint16_t)(((parser->buf[17]>>4|parser->buf[18]<<4)             & 0x07FFU));
	/* cppcheck-suppress misra-c2012-10.1 */
	/* cppcheck-suppress misra-c2012-10.4 */
	/* cppcheck-suppress misra-c2012-12.1 */
	parser->channel[13] = (uint16_t)(((parser->buf[18]>>7|parser->buf[19]<<1|parser->buf[20]<<9)  & 0x07FFU));
	/* cppcheck-suppress misra-c2012-10.1 */
	/* cppcheck-suppress misra-c2012-10.4 */
	/* cppcheck-suppress misra-c2012-12.1 */
	parser->channel[14] = (uint16_t)(((parser->buf[20]>>2|parser->buf[21]<<6)             & 0x07FFU));
	/* cppcheck-suppress misra-c2012-10.1 */
	/* cppcheck-suppress misra-c2012-10.4 */
	/* cppcheck-suppress misra-c2012-12.1 */
	parser->channel[15] = (uint16_t)(((parser->buf[21]>>5|parser->buf[22]<<3)             & 0x07FFU));
}

static int sbus_parse_byte(struct  sbus_parser_s *parser, uint8_t ch)
{
	int ret = 0;
	
	switch(parser->status){
		default:
			break;
		case SBUS_PARSER_STATUS_HEAD:
			if(ch == (uint8_t)0x0fU){
				parser->buf_wptr = 0;
				parser->buf[parser->buf_wptr] = ch;
				parser->buf_wptr++;
				parser->status = SBUS_PARSER_STATUS_DATA;
			}
			break;
		case SBUS_PARSER_STATUS_DATA:
			parser->buf[parser->buf_wptr] = ch;
			parser->buf_wptr++;
			if((parser->buf_wptr == 25) && (ch == 0x00U)){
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


static void sbus_copy_data(struct  sbus_parser_s *parser,uint16_t *ch)
{
	int i;
	
	for(i = 0; i < 16; i++){
		ch[i] = parser->channel[i];
	}
}

void manual_thread(void *argv)
{
    (void)argv;
    int i;
    int j;
    int sbus_fd;
    int ret;

    orb_topic_t manual_topic;
    uint8_t buf[64];
    struct sbus_parser_s sbus_parser;
    struct manual_cmd_s  manual;
    struct manual_cmd_s  manual_filtered;
    struct lt_serial_cfg_s cfg;
    float  manual_lost_timer = 0.0f;
    
    uint16_t decoded[MANUAL_CHANNEL_NUM];

    sbus_fd = vfs_open(SBUS_DEVICE,O_RDONLY);
    
    if(sbus_fd > -1){
        lsh_printf("sbus start\r\n");
        
        cfg.buad_rate = 100000;
        cfg.data_bits = DATA_BITS_8;
        cfg.parity    = PARITY_EVEN;
        cfg.stop_bits = STOP_BITS_2;
      
        (void)vfs_ioctl(sbus_fd,LT_DEVICE_CTRL_CONFIG,&cfg);
            
        char manual_topic_name[] = "manual";  // cppcheck-suppress misra-c2012-7.4
        manual_topic = orb_advertise(manual_topic_name,sizeof(struct manual_cmd_s));
        (void)sbus_parser_init(&sbus_parser);
    }else{
        lsh_printf("[SBUS]Can't open device\r\n");
    }

    for(j = 0; (int32_t)j < (int32_t)MANUAL_CHANNEL_NUM; j++){
        manual_filtered.channel[j] = 0.0f;
    }

    manual.signal_valid = false;
    
    while(1){
        ret = vfs_read(sbus_fd,buf,64);

        if(ret > 0){
            /* parse sbus message */
            for(i = 0; (int32_t)i < (int32_t)ret; i++){
                if(sbus_parse_byte(&sbus_parser,buf[i]) > 0){

                    manual_lost_timer = 0.0f;

                    sbus_copy_data(&sbus_parser,decoded);
                    
                    for(j = 0; (int32_t)j < (int32_t)MANUAL_CHANNEL_NUM; j++){ 
                        if(decoded[j] > (uint16_t)SBUS_CHANNEL_VALUE_MAX){
                            decoded[j] = SBUS_CHANNEL_VALUE_MAX;
                        }else if(decoded[j] < (uint16_t)SBUS_CHANNEL_VALUE_MIN){
                            decoded[j] = SBUS_CHANNEL_VALUE_MIN;
                        }else{
                            /* no action */
                        }
                        
                        int32_t raw_value = (int32_t)decoded[j] - (int32_t)SBUS_CHANNEL_VALUE_MIN;
                        float value = (float)raw_value;
                        
                        manual.channel[j] = value / (float)(((uint32_t)(SBUS_CHANNEL_VALUE_MAX - SBUS_CHANNEL_VALUE_MIN)) / 2U);  // cppcheck-suppress misra-c2012-10.8
                        manual.channel[j] -= 1.0f;

                        manual_filtered.channel[j] += (manual.channel[j] - manual_filtered.channel[j]) * 0.05f;
                    }

                    for(j = 0; (int32_t)j < (int32_t)MANUAL_SWITCH_NUM;j++){
                        if((j + 4) < MANUAL_CHANNEL_NUM){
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

                        for(j = 0; (int32_t)j < (int32_t)MANUAL_CHANNEL_NUM; j++){ 
                            double ch_diff = (double)(manual.channel[j] - manual_filtered.channel[j]);  // cppcheck-suppress misra-c2012-10.8
                            if(fabs(ch_diff) > 0.01){
                                do_manual_init = false;
                            }
                        }
                        if(do_manual_init){
                            for(j = 0; (int32_t)j < (int32_t)MANUAL_SWITCH_NUM;j++){
                                manual.switchs_last_status[j] = manual.switchs[j];
                            }
                            manual.signal_valid = true;
                            lsh_printf("manual signal comfirmed\r\n");
                        }
                    }

                    if(manual.signal_valid){
                        for(j = 0; (int32_t)j < (int32_t)MANUAL_SWITCH_NUM;j++){
                            if(manual.switchs[j] != manual.switchs_last_status[j]){
                                int switch_event_param;
                                char switch_event_name[9] = "SwitchA";  // cppcheck-suppress misra-c2012-7.4
                                
                                switch_event_name[8] = 0;
                                switch_event_name[6] = (char)((int)switch_event_name[6] + j);  // cppcheck-suppress misra-c2012-10.8
                                switch_event_param = manual.switchs[j];

                                (void)event_send(switch_event_name,switch_event_param);
                                manual.switchs_last_status[j] = manual.switchs[j];
                            }
                        }
                    }
                    (void)orb_publish(manual_topic,&manual,sizeof(manual));
                    manual.timestamp = hrtimer_get_us();
                    manual.valid_channles = 8;
                }
            }
        }

        manual_lost_timer += 0.02f;
        if(manual_lost_timer > 2.0f){
            if(manual.signal_valid){
                manual.signal_valid = false;
                lsh_printf("manual signal lost\r\n");
            }
        }

        (void)lt_msleep(20);
    }
}

void manual_start(void)
{
    char manual_thread_name[] = "manual";  // cppcheck-suppress misra-c2012-7.4
    (void)lt_thread_create(manual_thread,manual_thread_name,512,NULL,20);
}

int manual_main(int argc,char *argv[])  // cppcheck-suppress misra-c2012-8.7
{
    (void)argc;
    char start_cmd[] = "start";  // cppcheck-suppress misra-c2012-7.4
    if(strcmp(argv[1],start_cmd) == 0){
        lsh_printf("starting manual\r\n");
        manual_start();
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}
