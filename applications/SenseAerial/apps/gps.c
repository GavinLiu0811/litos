#include "gps.h"
#include "litos.h"
#include "lsh.h"
#include "board.h"
#include "uorb.h"
#include "hrtimer.h"


static void gps_uart_config(ubx_decoder_t *decoder,int buadrate)
{
    struct lt_serial_cfg_s cfg;

    cfg.buad_rate = buadrate;
    cfg.data_bits = DATA_BITS_8;
    cfg.parity = PARITY_NONE;
    cfg.stop_bits = STOP_BITS_1;

    (void)vfs_ioctl(decoder->uart_fd, LT_DEVICE_CTRL_CONFIG, &cfg);
    (void)vfs_ioctl(decoder->uart_fd, LT_DEVICE_CTRL_FIFOFLUSH, NULL);
}

static int gps_module_wait_ack(ubx_decoder_t *decoder,int timeout)
{
    uint8_t buf[32];
    int ret;
    int remaining = timeout;

    ubx_decoder_init(decoder);
    ubx_set_ack_state(decoder, UBX_ACK_WAITING);

    while (remaining > 0)
    {
        remaining--;
        ret = vfs_read(decoder->uart_fd, buf, 32);
        if (ret > 0)
        {
            int i;
            for (i = 0; i < ret; i++)
            {
                if (ubx_parse_char(decoder, buf[i]) > 0)
                {
                    if (ubx_get_ack_state(decoder) == UBX_ACK_GOT_ACK)
                    {
                        ubx_decoder_init(decoder);
                        return 1;  // cppcheck-suppress misra-c2012-15.5
                    }
                }
            }
        }
        lt_msleep(10);
    }

    return 0;
}

static int gps_module_detect(ubx_decoder_t *decoder,int buadrate,int timeout)
{
    uint8_t cbuf[32];
    int len;
    ubx_buf_t t_buf;  // cppcheck-suppress misra-c2012-19.2

    gps_uart_config(decoder,buadrate);

    (void)memset(&t_buf.payload_tx_cfg_prt, 0, sizeof(t_buf.payload_tx_cfg_prt));
    t_buf.payload_tx_cfg_prt.portID = UBX_TX_CFG_PRT_PORTID;
    t_buf.payload_tx_cfg_prt.mode = UBX_TX_CFG_PRT_MODE;
    t_buf.payload_tx_cfg_prt.baudRate = buadrate;
    t_buf.payload_tx_cfg_prt.inProtoMask = UBX_TX_CFG_PRT_INPROTOMASK;
    t_buf.payload_tx_cfg_prt.outProtoMask = UBX_TX_CFG_PRT_OUTPROTOMASK;
    len = ubx_pack_message(cbuf, (UBX_MSG_CFG_PRT), t_buf.raw, sizeof(t_buf.payload_tx_cfg_prt));  // cppcheck-suppress misra-c2012-10.1

    (void)vfs_write(decoder->uart_fd, cbuf, len);

    if (gps_module_wait_ack(decoder,timeout) > 0)
    {
        return 1;  // cppcheck-suppress misra-c2012-15.5
    }
    else
    {
        return 0;  // cppcheck-suppress misra-c2012-15.5
    }
}

static int gps_module_config(ubx_decoder_t *decoder)
{
	ubx_buf_t		t_buf;  // cppcheck-suppress misra-c2012-19.2
    uint8_t cbuf[64];
    int len;
	
    (void)memset(&t_buf.payload_tx_cfg_prt, 0, sizeof(t_buf.payload_tx_cfg_prt));
    t_buf.payload_tx_cfg_prt.portID		= UBX_TX_CFG_PRT_PORTID;
    t_buf.payload_tx_cfg_prt.mode		= UBX_TX_CFG_PRT_MODE;
    t_buf.payload_tx_cfg_prt.baudRate	= 115200;
    t_buf.payload_tx_cfg_prt.inProtoMask	= UBX_TX_CFG_PRT_INPROTOMASK;
    t_buf.payload_tx_cfg_prt.outProtoMask	= UBX_TX_CFG_PRT_OUTPROTOMASK;
    len = ubx_pack_message(cbuf, (UBX_MSG_CFG_PRT), t_buf.raw, sizeof(t_buf.payload_tx_cfg_prt));  // cppcheck-suppress misra-c2012-10.1
    (void)vfs_write(decoder->uart_fd, cbuf, len);
	lt_msleep(100);
    
	gps_uart_config(decoder,115200);
    
	(void)memset(&t_buf.payload_tx_cfg_msg, 0, sizeof(t_buf.payload_tx_cfg_msg));
	t_buf.payload_tx_cfg_msg.msgClass = UBX_CLASS_NAV;
	t_buf.payload_tx_cfg_msg.msgID    = UBX_ID_NAV_PVT;
	t_buf.payload_tx_cfg_msg.rate     = 1;
	len = ubx_pack_message(cbuf, (UBX_MSG_CFG_MSG), t_buf.raw, sizeof(t_buf.payload_tx_cfg_msg));  // cppcheck-suppress misra-c2012-10.1
    (void)vfs_write(decoder->uart_fd, cbuf, len);
	if(gps_module_wait_ack(decoder,50) == 0){
		lsh_printf("[GPS] configure GPS PVT message failed!\r\n");
		return 0;  // cppcheck-suppress misra-c2012-15.5
	}

	(void)memset(&t_buf.payload_tx_cfg_nav5, 0, sizeof(t_buf.payload_tx_cfg_nav5));
	t_buf.payload_tx_cfg_nav5.mask		= UBX_TX_CFG_NAV5_MASK;
	t_buf.payload_tx_cfg_nav5.dynModel	= UBX_TX_CFG_NAV5_DYNMODEL;
	t_buf.payload_tx_cfg_nav5.fixMode	= UBX_TX_CFG_NAV5_FIXMODE;
	len = ubx_pack_message(cbuf, (UBX_MSG_CFG_NAV5), t_buf.raw, sizeof(t_buf.payload_tx_cfg_nav5));  // cppcheck-suppress misra-c2012-10.1
    (void)vfs_write(decoder->uart_fd, cbuf, len);
	if(gps_module_wait_ack(decoder,50) == 0){
		lsh_printf("[GPS] configure GPS dynamic mode failed!\r\n");
		return 0;  // cppcheck-suppress misra-c2012-15.5
	}

	(void)memset(&t_buf.payload_tx_cfg_rate, 0, sizeof(t_buf.payload_tx_cfg_rate));
	t_buf.payload_tx_cfg_rate.measRate       = 100;    //100ms for 10Hz
	t_buf.payload_tx_cfg_rate.navRate        = UBX_TX_CFG_RATE_NAVRATE;
	t_buf.payload_tx_cfg_rate.timeRef        = UBX_TX_CFG_RATE_TIMEREF;
	len = ubx_pack_message(cbuf, (UBX_MSG_CFG_RATE), t_buf.raw, sizeof(t_buf.payload_tx_cfg_rate));  // cppcheck-suppress misra-c2012-10.1
    (void)vfs_write(decoder->uart_fd, cbuf, len);
	if(gps_module_wait_ack(decoder,50) == 0){
		lsh_printf("[GPS] Configure GPS output rate failed!\r\n");
		return 0;  // cppcheck-suppress misra-c2012-15.5
	}

	return 1;
}

void gps_thread(void *argv)
{
    (void)argv;
    int i;
    int len;
    uint8_t buffer[128];
    ubx_decoder_t decoder;    
    int gps_baudrate_list[] = {9600,115200,57600,9600,115200,57600};
    
    orb_topic_t gps_topic;

    lt_sleep(2);
    ubx_decoder_init(&decoder);
    
    decoder.uart_fd = vfs_open(GPS_DEVICE,O_RDWR);
    if(decoder.uart_fd < 0){
        lsh_printf("[GPS]can't open port %s\r\n",GPS_DEVICE);
    }
    
    size_t baudrate_count = sizeof(gps_baudrate_list) / sizeof(gps_baudrate_list[0]);
    for(i = 0; (size_t)i < baudrate_count; i++){
        lsh_printf("[GNSS]Detecting GPS module at buadrate %d\r\n",gps_baudrate_list[i]);
        
		if(gps_module_detect(&decoder,gps_baudrate_list[i],200) > 0){
			decoder._module_existed = true;
            lsh_printf("[GPS] GPS module found ,configing...!\r\n");
            if(gps_module_config(&decoder) > 0){
                lsh_printf("[GPS] GPS module config successful!\r\n");
            }else{
                lsh_printf("[GPS] GPS module config falied!\r\n");
            }
			break;
		}
	}
    
	if(decoder._module_existed == false){
		lsh_printf("[GPS] GPS module NOT found!!\r\n");
    }
    
    char gps_str[] = "gps";  // cppcheck-suppress misra-c2012-7.4
    gps_topic = orb_advertise(gps_str,sizeof(gps_info_s));
    
    while(1){
        if(decoder.uart_fd > -1){
            len = vfs_read(decoder.uart_fd, buffer, 128);

            if (len > 0){
                for (i = 0; i < len; i++){
                    if (ubx_parse_char(&decoder, buffer[i]) > 0){
                        decoder._gps_info.timestamp = hrtimer_get_us();
                        (void)orb_publish(gps_topic,&decoder._gps_info,sizeof(gps_info_s));
                    }
                }
            }
        }
        lt_msleep(10);
    }
}


void gps_start(void)
{
    char gps_thread_name[] = "GPS";  // cppcheck-suppress misra-c2012-7.4
    (void)lt_thread_create(gps_thread,gps_thread_name,512,NULL,15);
}


int gps_main(int argc,char *argv[])  // cppcheck-suppress misra-c2012-8.7
{
    (void)argc;
    char start_cmd[] = "start";  // cppcheck-suppress misra-c2012-7.4
    if(strcmp(argv[1],start_cmd) == 0){
        lsh_printf("starting gps \r\n");
        gps_start();
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}    
