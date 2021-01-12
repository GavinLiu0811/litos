#include "mavlink_stream.h"
#include "litos.h"


int mavlink_stream_send_msg(int fd,mavlink_message_t *msg)
{
    int len;
    unsigned char buf[256];
    
    len = mavlink_msg_to_send_buffer(buf,msg);
    return lt_dev_write(fd,buf,len,0);
}


void mavlink_stream_heartbeat(struct mavlink_channel_s *channle,struct mavlink_stream_s *stream)
{
    mavlink_message_t msg;
   
    mavlink_msg_heartbeat_pack(SYSTEM_ID,COMPONENT_ID,&msg,0, MAV_AUTOPILOT_PX4, 0x41, 0x00010000, 0x00 );
    mavlink_stream_send_msg(channle->fd,&msg);
}

void mavlink_stream_ping(struct mavlink_channel_s *channle,struct mavlink_stream_s *stream)
{
    mavlink_message_t msg;
        
    mavlink_msg_ping_pack( SYSTEM_ID,COMPONENT_ID,&msg,hrtimer_get_us(),mavlink_sequence,0,0);
    mavlink_stream_send_msg(channle->fd,&msg);
}

#include "imu.h"
#include "mag.h"

void mavlink_stream_highres_imu(struct mavlink_channel_s *channle,struct mavlink_stream_s *stream)
{
    mavlink_message_t msg;
    struct imu_data_s imu;
    struct mag_data_s mag;

    uint16_t fields_updated;


    fields_updated = 0;

    if(stream->orb_id[0] == NULL){
        stream->orb_id[0] = orb_subscribe("imu");
    }else{
        if(orb_copy(stream->orb_id[0],&imu,sizeof(imu),0) > 0){
            fields_updated |= 0x003F;   
        }else{
            memset(&imu,0x00,sizeof(imu));
        }
    }

    if(stream->orb_id[1] == NULL){
        stream->orb_id[1] = orb_subscribe("mag");
    }else{
        if(orb_copy(stream->orb_id[1],&mag,sizeof(mag),0) > 0){
            fields_updated |= 0x01C0; 
        }else{
            memset(&imu,0x00,sizeof(imu));
        }
    }

    mavlink_msg_highres_imu_pack(SYSTEM_ID,COMPONENT_ID,\
                    &msg,hrtimer_get_us(),\
                    imu.acc[0],imu.acc[1],imu.acc[2],\
                    imu.gyro[0],imu.gyro[1],imu.gyro[2],\
                    mag.data[0],mag.data[1],mag.data[2],\
                    0,0,0,0,fields_updated,0);

    mavlink_stream_send_msg(channle->fd,&msg);
}

struct mavlink_stream_s global_mavlink_streams[] = {
    {"HEARTBEAT",mavlink_stream_heartbeat,1000},
    {"PING",mavlink_stream_ping,5000},
    {"HIGHRES_IMU"mavlink_stream_highres_imu,20},
};