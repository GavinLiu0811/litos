#include "pilink_stream.h"
#include "litos.h"
#include "hrtimer.h"
#include "lsh.h"


void pilink_stream_heartbeat(int dev,struct pilink_stream_s *stream)
{
    unsigned char buf[128];
    struct pilink_pilot_heartbeat_s hb;

    hb.timestamp = hrtimer_get_us();

    int len = pilink_msg_pack(buf,PILINK_BOARD_ID, PILINK_TYPE_PILOT_HEARTBEAT,(unsigned char *)&hb,sizeof(hb));
    lt_dev_write(dev,buf,len,0);
}


#include "imu.h"
#include "mag.h"

void pilink_stream_imu(int dev,struct pilink_stream_s *stream)
{
    unsigned char buf[128];
    struct pilink_pilot_imu_s pimu;
    struct pilink_imu_stream_s *imu_stream = (struct pilink_imu_stream_s *)stream;
    
    struct imu_data_s imu;

    if(imu_stream->imu_id == NULL){
        imu_stream->imu_id = orb_subscribe("imu");
    }else{
        if(orb_copy(imu_stream->imu_id,&imu,sizeof(imu),0) > 0){
            for(int i = 0; i < 3; i++){
                pimu.acc[i]  = imu.acc.data[i];
                pimu.gyro[i] = imu.gyro.data[i];
            }

            pimu.timestamp = imu.timestamp;

            int len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_TYPE_PILOT_IMU,(unsigned char *)&pimu,sizeof(pimu));
            lt_dev_write(dev,buf,len,0);
        }
    }
}

#include "manual.h"

void pilink_stream_manual(int dev, struct pilink_stream_s *stream)
{
    unsigned char buf[128];
    struct pilink_pilot_manual_s pmanual;
    struct pilink_manual_stream_s *man_stream = (struct pilink_manual_stream_s *)stream;
    struct manual_cmd_s man_cmd;
        
    if(man_stream->manual_id == NULL){
        man_stream->manual_id = orb_subscribe("manual");
    }else{
        if(orb_copy(man_stream->manual_id,&man_cmd,sizeof(man_cmd),0) > 0){
            for(int i = 0; i < 16; i++){
                pmanual.channel[i] = man_cmd.channel[i];
            }

            pmanual.timestamp = man_cmd.timestamp;

            int len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_TYPE_PILOT_MANUAL,(unsigned char *)&pmanual,sizeof(pmanual));
            lt_dev_write(dev,buf,len,0);
        }
    }
}


#include "baro.h"

void pilink_stream_baro(int dev, struct pilink_stream_s *stream)
{
    unsigned char buf[128];
    struct pilink_pilot_baro_s pbaro;
    struct pilink_baro_stream_s *baro_stream = (struct pilink_baro_stream_s *)stream;
    struct baro_data_s baro_data;
        
    if(baro_stream->baro_id == NULL){
        baro_stream->baro_id = orb_subscribe("baro");
    }else{
        if(orb_copy(baro_stream->baro_id,&baro_data,sizeof(baro_data),0) > 0){
            pbaro.pressure  = baro_data.pressure;
            pbaro.altitude  = baro_data.alt;
            pbaro.timestamp = baro_data.timestamp;

            int len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_TYPE_PILOT_BARO,(unsigned char *)&pbaro,sizeof(pbaro));
            lt_dev_write(dev,buf,len,0);
        }
    }
}

#include "mag.h"

void pilink_stream_mag(int dev, struct pilink_stream_s *stream)
{
    unsigned char buf[128];
    struct pilink_pilot_mag_s pmag;
    struct pilink_mag_stream_s *mag_stream = (struct pilink_mag_stream_s *)stream;
    struct mag_data_s mag_data;
        
    if(mag_stream->mag_id == NULL){
        mag_stream->mag_id = orb_subscribe("baro");
    }else{
        if(orb_copy(mag_stream->mag_id,&mag_data,sizeof(mag_data),0) > 0){
            pmag.data[0]   = mag_data.raw.data[0];
            pmag.data[1]   = mag_data.raw.data[1];
            pmag.data[2]   = mag_data.raw.data[2];
            pmag.timestamp = mag_data.timestamp;

            int len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_TYPE_PILOT_MAG,(unsigned char *)&pmag,sizeof(pmag));
            lt_dev_write(dev,buf,len,0);
        }
    }
}


#include "attitude_estimator.h"

void pilink_stream_att(int dev, struct pilink_stream_s *stream)
{
    unsigned char buf[128];
    struct pilink_pilot_att_s patt;
    struct pilink_attitude_stream_s *att_stream = (struct pilink_attitude_stream_s *)stream;
    struct attitude_s att_data;
        
    if(att_stream->att_id == NULL){
        att_stream->att_id = orb_subscribe("attitude");
    }else{
        if(orb_copy(att_stream->att_id,&att_data,sizeof(att_data),0) > 0){
            patt.q[0] = att_data.q.w;
            patt.q[1] = att_data.q.x;
            patt.q[2] = att_data.q.y;
            patt.q[3] = att_data.q.z;

            patt.rate[0] = att_data.rate.data[0];
            patt.rate[1] = att_data.rate.data[1];
            patt.rate[2] = att_data.rate.data[2];

            patt.timestamp = att_data.timestamp;

            int len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_TYPE_PILOT_ATT,(unsigned char *)&patt,sizeof(patt));
            lt_dev_write(dev,buf,len,0);
            
        }
    }
}


#include "position_estimator.h"

void pilink_stream_local_pos(int dev, struct pilink_stream_s *stream)
{
    unsigned char buf[128];
    struct pilink_pilot_local_pos_s plpos;
    struct pilink_local_pos_stream_s *pos_stream = (struct pilink_local_pos_stream_s *)stream;
    struct inav_local_pos_s pos_data;
        
    if(pos_stream->local_pos_id == NULL){
        pos_stream->local_pos_id = orb_subscribe("local_pos");
    }else{
        if(orb_copy(pos_stream->local_pos_id,&pos_data,sizeof(pos_data),0) > 0){
            plpos.pos[0] = pos_data.pos.data[0];
            plpos.pos[1] = pos_data.pos.data[1];
            plpos.pos[2] = pos_data.pos.data[2];

            plpos.vel[0] = pos_data.vel.data[0];
            plpos.vel[1] = pos_data.vel.data[1];
            plpos.vel[2] = pos_data.vel.data[2];

            plpos.acc[0] = pos_data.acc.data[0];
            plpos.acc[1] = pos_data.acc.data[1];
            plpos.acc[2] = pos_data.acc.data[2];

            plpos.timestamp = pos_data.timestamp;

            int len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_TYPE_PILOT_LOCAL_POS,(unsigned char *)&plpos,sizeof(plpos));
            lt_dev_write(dev,buf,len,0);
            
        }
    }
}


void pilink_stream_pos_est_info(int dev, struct pilink_stream_s *stream)
{
    unsigned char buf[192];
    struct pilink_pilot_pos_estimator_s pi_est_info;
    struct pilink_pos_est_info_stream_s *est_stream = (struct pilink_pos_est_info_stream_s *)stream;
    struct position_estimator_info_s est_info;
        
    if(est_stream->est_info_id == NULL){
        est_stream->est_info_id = orb_subscribe("pos_est_info");
    }else{
        if(orb_copy(est_stream->est_info_id, &est_info, sizeof(est_info),0) > 0){

			for(int i = 0; i < 3; i++){
				pi_est_info.pos_gps[i]  = est_info.pos_gps.data[i];
				pi_est_info.vel_gps[i]  = est_info.vel_gps.data[i];
				pi_est_info.pos_vio[i]  = est_info.pos_vio.data[i];
				pi_est_info.vel_vio[i]  = est_info.vel_vio.data[i];
				pi_est_info.pos_est[i]  = est_info.pos_est.data[i];
				pi_est_info.vel_est[i]  = est_info.vel_est.data[i];
				pi_est_info.acc[i]      = est_info.acc.data[i];
				pi_est_info.acc_bias[i] = est_info.acc_bias.data[i];
			}

            pi_est_info.timestamp = est_info.timestamp;

            int len = pilink_msg_pack(buf, PILINK_BOARD_ID, PILINK_TYPE_PILOT_POS_EST_INFO, (unsigned char *)&pi_est_info, sizeof(pi_est_info));
            lt_dev_write(dev,buf,len,0);
        }
    }
}


#include "controller.h"
#include "quaternion.h"

void pilink_stream_setpoint(int dev, struct pilink_stream_s *stream)
{
    unsigned char buf[200];
    struct  pilink_pilot_setpoint_s psp;
    struct  pilink_setpoint_stream_s *sp_stream = (struct pilink_setpoint_stream_s *)stream;
    struct  controller_setpoint_s sp_data;
        
    if(sp_stream->setpoint_id == NULL){
        sp_stream->setpoint_id = orb_subscribe("setpoint");
    }else{
        if(orb_copy(sp_stream->setpoint_id,&sp_data,sizeof(sp_data),0) > 0){

            for(int i = 0; i < 3; i++){
                psp.pos[i] = sp_data.pos.data[i];
                psp.vel[i] = sp_data.vel.data[i];
                psp.acc[i] = sp_data.acc.data[i];
                psp.rate[i] = sp_data.rate.data[i];
                psp.force[i] = sp_data.force.data[i];
                psp.torque[i] = sp_data.torque.data[i];
            }

            struct quaternion_s qatt =  Q_from_eulur(sp_data.att);
            psp.qatt[0] = qatt.w;
            psp.qatt[1] = qatt.x;
            psp.qatt[2] = qatt.y;
            psp.qatt[3] = qatt.z;

            psp.timestamp = sp_data.timestamp;

            int len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_TYPE_PILOT_SETPOINT,(unsigned char *)&psp,sizeof(psp));
            lt_dev_write(dev,buf,len,0);
        }
    }
}


#include "actuator.h"

void pilink_stream_actuator(int dev, struct pilink_stream_s *stream)
{
    unsigned char buf[200];
    struct  pilink_pilot_actuator_s actuator;
    struct  pilink_actuator_stream_s *acs_stream = (struct pilink_actuator_stream_s *)stream;
    struct  actuator_output_s actuator_output;
        
    if(acs_stream->actuator_id == NULL){
        acs_stream->actuator_id = orb_subscribe("actuator");
    }else{
        if(orb_copy(acs_stream->actuator_id, &actuator_output, sizeof(actuator_output),0) > 0){

            for(int i = 0; i < 8; i++){
               	actuator.channel[i] = actuator_output.pwm.duty_cycle[i];
            }

            actuator.timestamp = actuator_output.timestamp;

            int len = pilink_msg_pack(buf, PILINK_BOARD_ID, PILINK_TYPE_PILOT_ACTUATOR, (unsigned char *)&actuator, sizeof(actuator));
            lt_dev_write(dev, buf, len, 0);
        }
    }
}


struct pilink_imu_stream_s           imu_stream          = {{"IMU",pilink_stream_imu,20,0},NULL};
struct pilink_heartbeat_stream_s     heartbeat_stream    = {{"HEARTBEAT",pilink_stream_heartbeat,1000,0}};
struct pilink_manual_stream_s        manual_stream       = {{"MANUAL",pilink_stream_manual,100,0},NULL};
struct pilink_mag_stream_s           mag_stram           = {{"MAG",pilink_stream_mag,100,0},NULL};
struct pilink_baro_stream_s          baro_stram          = {{"BARO",pilink_stream_baro,100,0},NULL};    
struct pilink_attitude_stream_s      att_stram           = {{"ATT",pilink_stream_att,20,0},NULL};    
struct pilink_local_pos_stream_s     local_pos_stram     = {{"LOCALPOS",pilink_stream_local_pos,50,0},NULL};    
struct pilink_setpoint_stream_s      setpoint_stream     = {{"SETPOINT",pilink_stream_setpoint,41,0},NULL};  
struct pilink_actuator_stream_s      actuator_stream     = {{"ACTUATOR",pilink_stream_actuator,40,0},NULL};  
struct pilink_pos_est_info_stream_s  pos_est_stream      = {{"POS_EST",pilink_stream_pos_est_info,20,0},NULL}; 


struct pilink_stream_s *global_pilink_streams[] = {
    &heartbeat_stream.stream,
    &imu_stream.stream,
    &manual_stream.stream,
    &mag_stram.stream,
    &baro_stram.stream,
    &att_stram.stream,
    &local_pos_stram.stream,
    &setpoint_stream.stream,
	&actuator_stream.stream,
	&pos_est_stream.stream,
    NULL   // last stream must be NULL, otherwise the stream ptr will overflow 
};
