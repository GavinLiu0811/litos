#include "pilink.h"

void pilink_handler_init(struct pilink_handler_s *handler)
{
    handler->status = GSTATUS_IDLE;
}

int pilink_handler_parse(struct pilink_handler_s *handler,unsigned char ch)
{
    switch(handler->status){
        case GSTATUS_IDLE:
            if(ch == PILINK_HEAD1){
                handler->status = GSTATUS_HEAD;
            }
            break;
        case GSTATUS_HEAD:
            if(ch == PILINK_HEAD2){
                handler->status = GSTATUS_SENDER;
            }else{
                handler->status = GSTATUS_IDLE;
            }
            break;
         case GSTATUS_SENDER:
            handler->sender = ch;
            handler->status = GSTATUS_PORT;
            break;
         
         case GSTATUS_PORT:
            handler->port = ch;
            handler->status = GSTATUS_LEN;
            break;
         case GSTATUS_LEN:
            handler->length = ch;
            handler->status = GSTATUS_DATA;
            handler->wptr = 0;
            break;
         case GSTATUS_DATA:
            handler->buf[handler->wptr++] = ch;
            if(handler->wptr > handler->length - 1){
                handler->status = GSTATUS_CHECK;
            }
            break;
         case GSTATUS_CHECK:
            handler->checksum = ch;
            handler->status = GSTATUS_END;
            handler->wptr = 0;
            break;
         case GSTATUS_END:
            if(ch == PILINK_END1){
                handler->status = GSTATUS_OK;
            }else{     
                /* length is enough, but end byte 1 missed*/
                handler->status = GSTATUS_IDLE;
                return -1;
            }
            break;
         case GSTATUS_OK:
            if(ch == PILINK_END2){
                if(handler->checksum == pilink_handler_calc_checksum(handler)){
                    handler->status = GSTATUS_IDLE;
                    return 1;
                }else{
                    handler->status = GSTATUS_IDLE;
                    return -2;
                }
            }else{
                handler->status = GSTATUS_IDLE;
            }
            break;
        default:
            handler->status = GSTATUS_IDLE;
            break;
    };
    return 0;
}

unsigned char pilink_handler_calc_checksum(struct pilink_handler_s *handler)
{
    int i;
    unsigned int sum;
    unsigned char *ptr;
    
    for(i = 0, sum = 0, ptr = &handler->sender; i < handler->length + 3; i++){
        sum += ptr[i];
    }
    
    return (unsigned char)(sum & 0xFF);
}

unsigned char* pilink_handler_get_data(struct pilink_handler_s *handler)
{
    return handler->buf;
}

int pilink_msg_pack(unsigned char *buffer,unsigned char sender,unsigned char port, unsigned char *dat, unsigned char len)
{ 
    unsigned int sum;
    int counter = 0;
    int i;
    
    buffer[counter++] = PILINK_HEAD1;
    buffer[counter++] = PILINK_HEAD2;
    buffer[counter++] = sender;
    buffer[counter++] = port;
    buffer[counter++] = len;
    
    for(i = 0; i < len; i++){
        buffer[counter++] = dat[i];
    }
    
    for(i = 0, sum = 0;i < len + 3; i++){
        sum += buffer[i+2];
    }
    buffer[counter++] = (unsigned char)(sum & 0xFF);
    buffer[counter++] = PILINK_END1;
    buffer[counter++] = PILINK_END2;
    
    return counter;
}

