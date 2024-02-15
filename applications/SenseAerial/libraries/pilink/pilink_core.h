#ifndef _PILINK_CORE_H_
#define _PILINK_CORE_H_




/**************************************************************************************************
 *  
 *                            Structure of Pilink message:
 * 
 * ------------------------------------------------------------------------------------------------
 * Segment:  |  Header   | Sender id |  Type     |  Length   |   Data    |  Checksum  |   Tail    |
 * ------------------------------------------------------------------------------------------------
 * Data Type:|  uint16_t | uint8_t   |  uint16_t |  uint16_t  |  uint8_t  |  uint8_t   |  uint16_t |
 * ------------------------------------------------------------------------------------------------
 * Length:   |  2 Bytes  |  1 Byte   |  2 Byte   |  2 Byte    |  N Bytes  |   1 Byte   |  uint16_t |
 * ------------------------------------------------------------------------------------------------
 * 
 *  1. checksum is sum of Data
 *  2. N is indicated by Length 
 * 
 * ***********************************************************************************************/



#define PILINK_HEAD1   0xFA
#define PILINK_HEAD2   0xAA

#define PILINK_END1    0xFE
#define PILINK_END2    0xFD

#define PILINK_HANDLER_BUFFER_LENGTH  512


enum pilink_status_e{
    GSTATUS_IDLE = 0,
    GSTATUS_HEAD,
    GSTATUS_SENDER,
    GSTATUS_PORT1,
    GSTATUS_PORT2,
    GSTATUS_LEN1,
    GSTATUS_LEN2,
    GSTATUS_DATA,
    GSTATUS_CHECK,
    GSTATUS_END1,
    GSTATUS_END2,
};

struct pilink_handler_s{
    enum pilink_status_e status;
    
    unsigned char   sender;
    unsigned short  type;
    unsigned short  length;
    unsigned char   checksum;
    unsigned short  wptr;
    unsigned char   buf[PILINK_HANDLER_BUFFER_LENGTH];
    
};


#ifdef __cplusplus
extern "C" {
#endif

void            pilink_handler_init(struct pilink_handler_s *handler);
int             pilink_handler_parse(struct pilink_handler_s *handler,unsigned char ch);
unsigned char   pilink_handler_calc_checksum(struct pilink_handler_s *handler);
unsigned char*  pilink_handler_get_data(struct pilink_handler_s *handler);
int             pilink_msg_pack(unsigned char *buffer,unsigned char sender,unsigned short type, unsigned char *dat, unsigned short len);

#ifdef __cplusplus
}
#endif


#define PILINK_TYPE_FLOAT             0x0001
#define PILINK_TYPE_INT               0x0002
#define PILINK_TYPE_STRING            0x0003


struct pilink_string_s{
    unsigned long long timestamp;
    unsigned char len;
    char msg[PILINK_HANDLER_BUFFER_LENGTH / 4];
};


#endif