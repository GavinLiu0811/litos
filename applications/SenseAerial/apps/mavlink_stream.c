#include "mavlink_stream.h"
#include "litos.h"
#include "hrtimer.h"
#include "lsh.h"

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
   
    mavlink_msg_heartbeat_pack(SYSTEM_ID,COMPONENT_ID,&msg,0, MAV_AUTOPILOT_GENERIC, 0x41, 0x00010000, 0x00 );
    mavlink_stream_send_msg(channle->fd,&msg);
}

void mavlink_stream_ping(struct mavlink_channel_s *channle,struct mavlink_stream_s *stream)
{
    struct mavlink_ping_stream_s *ping_stream = (struct mavlink_ping_stream_s *)stream;
    mavlink_message_t msg;
        
    ping_stream->sequence++;
    
    mavlink_msg_ping_pack( SYSTEM_ID,COMPONENT_ID,&msg,hrtimer_get_us(),ping_stream->sequence,0,0);
    mavlink_stream_send_msg(channle->fd,&msg);
}

#include "imu.h"
#include "mag.h"

void mavlink_stream_highres_imu(struct mavlink_channel_s *channle,struct mavlink_stream_s *stream)
{
    struct mavlink_highres_imu_stream_s *heartbeat_stream = (struct mavlink_highres_imu_stream_s *)stream;
    
    mavlink_message_t msg;
    struct imu_data_s imu;
    struct mag_data_s mag;

    uint16_t fields_updated;


    fields_updated = 0;

    if(heartbeat_stream->imu_id == NULL){
        heartbeat_stream->imu_id = orb_subscribe("imu");
    }else{
        if(orb_copy(heartbeat_stream->imu_id,&imu,sizeof(imu),0) > 0){
            fields_updated |= 0x003F;   
        }else{
            memset(&imu,0x00,sizeof(imu));
        }
    }

    if(heartbeat_stream->mag_id == NULL){
        heartbeat_stream->mag_id = orb_subscribe("mag");
    }else{
        if(orb_copy(heartbeat_stream->mag_id,&mag,sizeof(mag),0) > 0){
            fields_updated |= 0x01C0; 
                mavlink_msg_highres_imu_pack(SYSTEM_ID,COMPONENT_ID,\
                    &msg,imu.timestamp,\
                    mag.data.data[0],mag.data.data[1],mag.data.data[2],\
                    imu.gyro.data[0],imu.gyro.data[1],imu.gyro.data[2],\
                    mag.caled.data[0],mag.caled.data[1],mag.caled.data[2],\
                    0,0,0,0,fields_updated,0);

            mavlink_stream_send_msg(channle->fd,&msg);
        }
    }
}

#include "attitude_estimator.h"

void mavlink_stream_attitude(struct mavlink_channel_s *channle,struct mavlink_stream_s *stream)
{
    struct mavlink_attitude_stream_s *att_stream = (struct mavlink_attitude_stream_s *)stream;
    struct attitude_s att;

    mavlink_message_t msg;
    
    if(att_stream->att_id == NULL){
        att_stream->att_id = orb_subscribe("attitude");
    }else{
        if(orb_copy(att_stream->att_id,&att,sizeof(att),0) > 0){
            mavlink_msg_attitude_pack( SYSTEM_ID,COMPONENT_ID,&msg,hrtimer_get_us() / 1000,\
                        att.eulur.roll,att.eulur.pitch,att.eulur.yaw,att.rate.data[0],att.rate.data[1],att.rate.data[2]);
            mavlink_stream_send_msg(channle->fd,&msg);
        }
    }
}


#include "manual.h"

void mavlink_stream_manual(struct mavlink_channel_s *channle,struct mavlink_stream_s *stream)
{
    struct mavlink_manual_stream_s *man_stream = (struct mavlink_manual_stream_s *)stream;
    struct manual_cmd_s man_cmd;
    mavlink_message_t msg;
        
    if(man_stream->manual_id == NULL){
        man_stream->manual_id = orb_subscribe("manual");
    }else{
        if(orb_copy(man_stream->manual_id,&man_cmd,sizeof(man_cmd),0) > 0){
            mavlink_msg_manual_setpoint_pack( SYSTEM_ID,COMPONENT_ID,&msg,hrtimer_get_us() / 1000,\
                        man_cmd.channel[0],man_cmd.channel[1],man_cmd.channel[3],man_cmd.channel[2],man_cmd.switchs[0],man_cmd.switchs[1]);
            mavlink_stream_send_msg(channle->fd,&msg);
        }
    }
}

#include "controller.h"

void mavlink_stream_setpoint(struct mavlink_channel_s *channle,struct mavlink_stream_s *stream)
{
    struct mavlink_setpoint_stream_s *sp_stream = (struct mavlink_setpoint_stream_s *)stream;
    struct controller_setpoint_s sp;
    mavlink_message_t msg;
    
    struct quaternion_s spq;
    struct eulur_s spe;
    float  att_sp_q[4];
        
    if(sp_stream->setpoint_id == NULL){
        sp_stream->setpoint_id = orb_subscribe("setpoint");
    }else{
        if(orb_copy(sp_stream->setpoint_id,&sp,sizeof(sp),0) > 0){
            spe.roll = sp.att.data[0];
            spe.pitch = sp.att.data[1];
            spe.yaw = sp.att.data[2];
            
            spq = Q_from_eulur(spe);
            
            att_sp_q[0] = spq.w;
            att_sp_q[1] = spq.x;
            att_sp_q[2] = spq.y;
            att_sp_q[3] = spq.z;
            
            mavlink_msg_attitude_target_pack( SYSTEM_ID,COMPONENT_ID,&msg,hrtimer_get_us() / 1000,\
                                  0xFF,att_sp_q,sp.rate.data[0],sp.rate.data[1],sp.rate.data[2],sp.force.data[2]);
            mavlink_stream_send_msg(channle->fd,&msg);
        }
    }
}

#include "inav.h"

void mavlink_stream_local_pos(struct mavlink_channel_s *channle,struct mavlink_stream_s *stream)
{
    struct mavlink_local_pos_stream_s *lp_stream = (struct mavlink_local_pos_stream_s *)stream;
    struct inav_local_pos_s local_pos;
    mavlink_message_t msg;
    
        
    if(lp_stream->local_pos_id == NULL){
        lp_stream->local_pos_id = orb_subscribe("local_pos");
    }else{
        if(orb_copy(lp_stream->local_pos_id,&local_pos,sizeof(local_pos),0) > 0){
            mavlink_msg_local_position_ned_pack( SYSTEM_ID,COMPONENT_ID,&msg,hrtimer_get_us() / 1000,\
                            local_pos.pos.data[0],local_pos.pos.data[1],local_pos.pos.data[2],\
                            local_pos.vel.data[0],local_pos.vel.data[1],local_pos.vel.data[2]);
            mavlink_stream_send_msg(channle->fd,&msg);
        }
    }
}


#include "baro.h"

void mavlink_stream_altitude(struct mavlink_channel_s *channle,struct mavlink_stream_s *stream)
{
    struct mavlink_altitude_stream_s *alt_stream = (struct mavlink_altitude_stream_s *)stream;
    struct baro_data_s baro;
    mavlink_message_t msg;
        
    if(alt_stream->baro_id == NULL){
        alt_stream->baro_id = orb_subscribe("baro");
    }else{
        if(orb_copy(alt_stream->baro_id,&baro,sizeof(baro),0) > 0){
            mavlink_msg_altitude_pack(SYSTEM_ID,COMPONENT_ID, &msg,hrtimer_get_us(),
                        baro.pressure * 0.001f,baro.alt,baro.temperature,0, 0, 0);
            mavlink_stream_send_msg(channle->fd,&msg);
        }
    }
}

struct mavlink_highres_imu_stream_s highres_imu_stream  = {{"HIGHRES IMU",mavlink_stream_highres_imu,50,0},NULL,NULL};
struct mavlink_heartbeat_stream_s   heartbeat_stream    = {{"HEARTBEAT",mavlink_stream_heartbeat,1000,0}};
struct mavlink_ping_stream_s        ping_stream         = {{"PING",mavlink_stream_ping,5000,0},0};
struct mavlink_attitude_stream_s    attitude_stream     = {{"ATTITUDE",mavlink_stream_attitude,50,0},NULL};
struct mavlink_manual_stream_s      manual_stream       = {{"MANUAL",mavlink_stream_manual,50,0},NULL};
struct mavlink_setpoint_stream_s    setpoint_stream     = {{"SETPOINT",mavlink_stream_setpoint,100,0},NULL};
struct mavlink_local_pos_stream_s   local_pos_stream    = {{"LOCAL_POSITION_NED",mavlink_stream_local_pos,100,0},NULL};
struct mavlink_altitude_stream_s    altitude_stream    =  {{"ALTITUDE",mavlink_stream_altitude,20,0},NULL};
     
struct mavlink_stream_s *global_mavlink_streams[] = {
    &heartbeat_stream.stream,
    &highres_imu_stream.stream,
    &ping_stream.stream,
    &attitude_stream.stream,
    &manual_stream.stream,
    &setpoint_stream.stream,
    &local_pos_stream.stream,
    &altitude_stream.stream,
    NULL   // last stream must be NULL, otherwise the stream ptr will overflow 
};
