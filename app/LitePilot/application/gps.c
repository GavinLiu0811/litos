#include "gps.h"
#include "litos.h"
#include "lsh.h"
#include "board.h"
#include "uorb.h"
#include "hrtimer.h"

void gps_uart_config(ubx_decoder_t *decoder,int buadrate)
{
    struct lt_serial_cfg_s cfg;

    cfg.buad_rate = buadrate;
    cfg.data_bits = DATA_BITS_8;
    cfg.parity = PARITY_NONE;
    cfg.stop_bits = STOP_BITS_1;

    lt_dev_ioctl(decoder->uart_fd, LT_DEVICE_CTRL_CONFIG, &cfg);
    lt_dev_ioctl(decoder->uart_fd, LT_DEVICE_CTRL_FIFOFLUSH, NULL);
}

int gps_module_wait_ack(ubx_decoder_t *decoder,int timeout)
{
    uint8_t buf[32];
    int ret;

    ubx_decoder_init(decoder);
    ubx_set_ack_state(decoder, UBX_ACK_WAITING);

    while (timeout--)
    {
        ret = lt_dev_read(decoder->uart_fd, buf, 32, 0);
        if (ret > 0)
        {
            for (int i = 0; i < ret; i++)
            {

                if (ubx_parse_char(decoder, buf[i]) > 0)
                {
                    if (ubx_get_ack_state(decoder) == UBX_ACK_GOT_ACK)
                    {
                        ubx_decoder_init(decoder);
                        return 1;
                    }
                }
            }
        }
        lt_msleep(10);
    }

    return 0;
}

int gps_module_detect(ubx_decoder_t *decoder,int buadrate,int timeout)
{
    uint8_t cbuf[32];
    int len;
    ubx_buf_t t_buf;

    gps_uart_config(decoder,buadrate);

    memset(&t_buf.payload_tx_cfg_prt, 0, sizeof(t_buf.payload_tx_cfg_prt));
    t_buf.payload_tx_cfg_prt.portID = UBX_TX_CFG_PRT_PORTID;
    t_buf.payload_tx_cfg_prt.mode = UBX_TX_CFG_PRT_MODE;
    t_buf.payload_tx_cfg_prt.baudRate = buadrate;
    t_buf.payload_tx_cfg_prt.inProtoMask = UBX_TX_CFG_PRT_INPROTOMASK;
    t_buf.payload_tx_cfg_prt.outProtoMask = UBX_TX_CFG_PRT_OUTPROTOMASK;

    len = ubx_pack_message(cbuf, UBX_MSG_CFG_PRT, t_buf.raw, sizeof(t_buf.payload_tx_cfg_prt));

    lt_dev_write(decoder->uart_fd, cbuf, len, 0);

    if (gps_module_wait_ack(decoder,timeout) > 0)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

int gps_module_config(ubx_decoder_t *decoder)
{
	ubx_buf_t		t_buf;
    uint8_t cbuf[64];
    int len;
	
    memset(&t_buf.payload_tx_cfg_prt, 0, sizeof(t_buf.payload_tx_cfg_prt));
    t_buf.payload_tx_cfg_prt.portID		= UBX_TX_CFG_PRT_PORTID;
    t_buf.payload_tx_cfg_prt.mode		= UBX_TX_CFG_PRT_MODE;
    t_buf.payload_tx_cfg_prt.baudRate	= 115200;
    t_buf.payload_tx_cfg_prt.inProtoMask	= UBX_TX_CFG_PRT_INPROTOMASK;
    t_buf.payload_tx_cfg_prt.outProtoMask	= UBX_TX_CFG_PRT_OUTPROTOMASK;
    len = ubx_pack_message(cbuf, UBX_MSG_CFG_PRT, t_buf.raw, sizeof(t_buf.payload_tx_cfg_prt));
    lt_dev_write(decoder->uart_fd, cbuf, len, 0);
	lt_msleep(100);
    
	gps_uart_config(decoder,115200);
    
	memset(&t_buf.payload_tx_cfg_msg, 0, sizeof(t_buf.payload_tx_cfg_msg));
	t_buf.payload_tx_cfg_msg.msgClass = UBX_CLASS_NAV;
	t_buf.payload_tx_cfg_msg.msgID    = UBX_ID_NAV_PVT;
	t_buf.payload_tx_cfg_msg.rate     = 1;
	len = ubx_pack_message(cbuf, UBX_MSG_CFG_MSG, t_buf.raw, sizeof(t_buf.payload_tx_cfg_msg));
    lt_dev_write(decoder->uart_fd, cbuf, len, 0);
	if(gps_module_wait_ack(decoder,50) == 0){
		lsh_printf("[GPS] configure GPS PVT message failed!\r\n");
		return 0;
	}

	memset(&t_buf.payload_tx_cfg_nav5, 0, sizeof(t_buf.payload_tx_cfg_nav5));
	t_buf.payload_tx_cfg_nav5.mask		= UBX_TX_CFG_NAV5_MASK;
	t_buf.payload_tx_cfg_nav5.dynModel	= UBX_TX_CFG_NAV5_DYNMODEL;
	t_buf.payload_tx_cfg_nav5.fixMode	= UBX_TX_CFG_NAV5_FIXMODE;
	len = ubx_pack_message(cbuf, UBX_MSG_CFG_NAV5, t_buf.raw, sizeof(t_buf.payload_tx_cfg_nav5));
    lt_dev_write(decoder->uart_fd, cbuf, len, 0);
	if(gps_module_wait_ack(decoder,50) == 0){
		lsh_printf("[GPS] configure GPS dynamic mode failed!\r\n");
		return 0;
	}

	memset(&t_buf.payload_tx_cfg_rate, 0, sizeof(t_buf.payload_tx_cfg_rate));
	t_buf.payload_tx_cfg_rate.measRate       = 100;    //100ms for 10Hz
	t_buf.payload_tx_cfg_rate.navRate        = UBX_TX_CFG_RATE_NAVRATE;
	t_buf.payload_tx_cfg_rate.timeRef        = UBX_TX_CFG_RATE_TIMEREF;

	len = ubx_pack_message(cbuf, UBX_MSG_CFG_RATE, t_buf.raw, sizeof(t_buf.payload_tx_cfg_rate));
    lt_dev_write(decoder->uart_fd, cbuf, len, 0);
	if(gps_module_wait_ack(decoder,50) == 0){
		lsh_printf("[GPS] Configure GPS output rate failed!\r\n");
		return 0;
	}

	return 1;
}

void gps_thread(void *argv)
{
    int i;
    int len;
    uint8_t buffer[128];
    ubx_decoder_t decoder;    
    int gps_baudrate_list[] = {9600,9600,57600,57600,115200,115200};
    
    orb_topic_t gps_topic;

    
    lt_sleep(2);
    ubx_decoder_init(&decoder);
    
    decoder.uart_fd = lt_dev_open(GPS_DEVICE,O_RDWR | LT_DEVICE_FLAG_INT_TX | LT_DEVICE_FLAG_INT_RX);
    
    for(i = 0;i < sizeof(gps_baudrate_list) / sizeof(int);i++){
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
    
    gps_topic = orb_advertise("gps",sizeof(gps_info_s));
    
    while(1){
        if(decoder.uart_fd > -1){
            len = lt_dev_read(decoder.uart_fd, buffer, 128, 0);

            if (len > 0)
            {
                for (i = 0; i < len; i++)
                {
                    if (ubx_parse_char(&decoder, buffer[i]) > 0)
                    {
                        decoder._gps_info.timestamp = hrtimer_get_us();
                        orb_publish(gps_topic,&decoder._gps_info,sizeof(gps_info_s));
                       
                        //				dprintf("p:%12d %12d %12d v:%4.1f %4.1f ep: %8.5f %8.5f    sn:%d\r\n",
                        //						gps.lat,gps.lon,gps.alt,gps.vel_n_m_s,gps.vel_e_m_s,gps.eph,gps.epv,gps.satellites_used);
                    }
                }
            }
            
        }
        lt_msleep(40);
        
    }
}


void gps_start(void)
{
    lt_thread_create(gps_thread,(char *)"GPS",512,NULL,15);
}


int  gps_main(int argc,char *argv[])
{
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("starting gps \r\n");
        gps_start();
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}    
