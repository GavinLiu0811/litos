#ifndef _PILINK_H_
#define _PILINK_H_


#define PILINK_HEAD1   0xFA
#define PILINK_HEAD2   0xAA

#define PILINK_END1    0xFE
#define PILINK_END2    0xFD


#define PILINK_PORT_ID_FLOAT_DATA        0x01
#define PILINK_PORT_ID_INT_DATA          0x02
#define PILINK_PORT_ID_CHAR_DATA         0x03
#define PILINK_PORT_ID_STRUCT            0x04

#define PILINK_PORT_ID_SHELL             0x0A
#define PILINK_PORT_ID_PARAM             0x0B
#define PILINK_PORT_ID_WAYPOINT          0x0C
#define PILINK_PORT_ID_COMMAND           0x0D


#define PILINK_MSG_ID_GENERAL_DATA1         0x01
#define PILINK_MSG_ID_GENERAL_DATA2         0x02
#define PILINK_MSG_ID_DATA_NAME             0x03
#define PILINK_MSG_ID_DATA_NAME_QUERY       0x04

#ifdef __cplusplus
extern "C" {
#endif

enum pilink_status_e{
    GSTATUS_IDLE = 0,
    GSTATUS_HEAD,
    GSTATUS_SENDER,
    GSTATUS_PORT,
    GSTATUS_LEN,
    GSTATUS_DATA,
    GSTATUS_CHECK,
    GSTATUS_END,
    GSTATUS_OK,
};

#pragma pack(1)
struct pilink_handler_s{
    enum pilink_status_e status;
    
    unsigned char sender;
    unsigned char port;
    unsigned char length;
    unsigned char buf[256];
    unsigned char checksum;
    unsigned char wptr;
};

struct pilink_general_float_s{
    unsigned char module;
    unsigned char id;
    float         value;
};

struct pilink_general_int_s{
    unsigned char module;
    unsigned char id;
    int           value;
};
#pragma pack()

void pilink_handler_init(struct pilink_handler_s *handler);
int pilink_handler_parse(struct pilink_handler_s *handler,unsigned char ch);
unsigned char pilink_handler_calc_checksum(struct pilink_handler_s *handler);
unsigned char* pilink_handler_get_data(struct pilink_handler_s *handler);
int pilink_msg_pack(unsigned char *buffer,unsigned char sender,unsigned char port, unsigned char *dat, unsigned char len);


#ifdef __cplusplus
}
#endif
#endif
