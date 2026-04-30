#include "pilink_stream.h"
#include "litos.h"
#include "hrtimer.h"
#include "lsh.h"
#include "vfs.h"
#include "imu.h"
#include "mag.h"
#include "manual.h"
#include "baro.h"
#include "attitude_estimator.h"
#include "position_estimator.h"
#include "controller.h"
#include "quaternion.h"
#include "actuator.h"


/* Topic subscription strings */
static char sub_attitude[] = "attitude";  // cppcheck-suppress misra-c2012-7.4
static char sub_baro[] = "baro";  // cppcheck-suppress misra-c2012-7.4
static char sub_imu[] = "imu";  // cppcheck-suppress misra-c2012-7.4
static char sub_local_po[] = "local_pos";  // cppcheck-suppress misra-c2012-7.4
static char sub_manual[] = "manual";  // cppcheck-suppress misra-c2012-7.4
static char sub_mag[] = "mag";  // cppcheck-suppress misra-c2012-7.4
static char sub_pos_est_[] = "pos_est_info";  // cppcheck-suppress misra-c2012-7.4
static char sub_setpoint[] = "setpoint";  // cppcheck-suppress misra-c2012-7.4


static void pilink_stream_heartbeat(int dev,struct pilink_stream_s *stream)
{
    (void)dev;
    (void)stream;
    unsigned char buf[128];
    struct pilink_pilot_heartbeat_s hb;

    hb.timestamp = hrtimer_get_us();

    int len = pilink_msg_pack(buf,PILINK_BOARD_ID, PILINK_TYPE_PILOT_HEARTBEAT,(unsigned char *)&hb,sizeof(hb));
    (void)vfs_write(dev,buf,len);
}



static void pilink_stream_imu(int dev,struct pilink_stream_s *stream)
{
    unsigned char buf[128];
    struct pilink_pilot_imu_s pimu;
    struct pilink_imu_stream_s *imu_stream = (struct pilink_imu_stream_s *)stream;  // cppcheck-suppress misra-c2012-11.3
    
    struct imu_data_s imu;

    if(imu_stream->imu_id == NULL){
        imu_stream->imu_id = orb_subscribe(sub_imu);
    }else{
        if(orb_copy(imu_stream->imu_id,&imu,sizeof(imu),0) > 0){
            for(int i = 0; i < 3; i++){
                pimu.acc[i]  = imu.acc.data[i];
                pimu.gyro[i] = imu.gyro.data[i];
            }

            pimu.timestamp = imu.timestamp;

            int len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_TYPE_PILOT_IMU,(unsigned char *)&pimu,sizeof(pimu));
            (void)vfs_write(dev,buf,len);
        }
    }
}


static void pilink_stream_manual(int dev, struct pilink_stream_s *stream)
{
    unsigned char buf[128];
    struct pilink_pilot_manual_s pmanual;
    struct pilink_manual_stream_s *man_stream = (struct pilink_manual_stream_s *)stream;  // cppcheck-suppress misra-c2012-11.3
    struct manual_cmd_s man_cmd;
        
    if(man_stream->manual_id == NULL){
        man_stream->manual_id = orb_subscribe(sub_manual);
    }else{
        if(orb_copy(man_stream->manual_id,&man_cmd,sizeof(man_cmd),0) > 0){
            for(int i = 0; i < 16; i++){
                pmanual.channel[i] = man_cmd.channel[i];
            }

            pmanual.timestamp = man_cmd.timestamp;

            int len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_TYPE_PILOT_MANUAL,(unsigned char *)&pmanual,sizeof(pmanual));
            (void)vfs_write(dev,buf,len);
        }
    }
}



static void pilink_stream_baro(int dev, struct pilink_stream_s *stream)
{
    unsigned char buf[128];
    struct pilink_pilot_baro_s pbaro;
    struct pilink_baro_stream_s *baro_stream = (struct pilink_baro_stream_s *)stream;  // cppcheck-suppress misra-c2012-11.3
    struct baro_data_s baro_data;
        
    if(baro_stream->baro_id == NULL){
        baro_stream->baro_id = orb_subscribe(sub_baro);
    }else{
        if(orb_copy(baro_stream->baro_id,&baro_data,sizeof(baro_data),0) > 0){
            pbaro.pressure  = baro_data.pressure;
            pbaro.altitude  = baro_data.alt;
            pbaro.timestamp = baro_data.timestamp;

            int len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_TYPE_PILOT_BARO,(unsigned char *)&pbaro,sizeof(pbaro));
            (void)vfs_write(dev,buf,len);
        }
    }
}


static void pilink_stream_mag(int dev, struct pilink_stream_s *stream)
{
    unsigned char buf[128];
    struct pilink_pilot_mag_s pmag;
    struct pilink_mag_stream_s *mag_stream = (struct pilink_mag_stream_s *)stream;  // cppcheck-suppress misra-c2012-11.3
    struct mag_data_s mag_data;
        
    if(mag_stream->mag_id == NULL){
        mag_stream->mag_id = orb_subscribe(sub_mag);
    }else{
        if(orb_copy(mag_stream->mag_id,&mag_data,sizeof(mag_data),0) > 0){
            pmag.data[0]   = mag_data.raw.data[0];
            pmag.data[1]   = mag_data.raw.data[1];
            pmag.data[2]   = mag_data.raw.data[2];
            pmag.timestamp = mag_data.timestamp;

            int len = pilink_msg_pack(buf,PILINK_BOARD_ID,PILINK_TYPE_PILOT_MAG,(unsigned char *)&pmag,sizeof(pmag));
            (void)vfs_write(dev,buf,len);
        }
    }
}



static void pilink_stream_att(int dev, struct pilink_stream_s *stream)
{
    unsigned char buf[128];
    struct pilink_pilot_att_s patt;
    struct pilink_attitude_stream_s *att_stream = (struct pilink_attitude_stream_s *)stream;  // cppcheck-suppress misra-c2012-11.3
    struct attitude_s att_data;
        
    if(att_stream->att_id == NULL){
        att_stream->att_id = orb_subscribe(sub_attitude);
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
            (void)vfs_write(dev,buf,len);
            
        }
    }
}



static void pilink_stream_local_pos(int dev, struct pilink_stream_s *stream)
{
    unsigned char buf[128];
    struct pilink_pilot_local_pos_s plpos;
    struct pilink_local_pos_stream_s *pos_stream = (struct pilink_local_pos_stream_s *)stream;  // cppcheck-suppress misra-c2012-11.3
    struct inav_local_pos_s pos_data;
        
    if(pos_stream->local_pos_id == NULL){
        pos_stream->local_pos_id = orb_subscribe(sub_local_po);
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
            (void)vfs_write(dev,buf,len);
            
        }
    }
}


static void pilink_stream_pos_est_info(int dev, struct pilink_stream_s *stream)
{
    unsigned char buf[192];
    struct pilink_pilot_pos_estimator_s pi_est_info;
    struct pilink_pos_est_info_stream_s *est_stream = (struct pilink_pos_est_info_stream_s *)stream;  // cppcheck-suppress misra-c2012-11.3
    struct position_estimator_info_s est_info;
        
    if(est_stream->est_info_id == NULL){
        est_stream->est_info_id = orb_subscribe(sub_pos_est_);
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
            (void)vfs_write(dev,buf,len);
        }
    }
}



static void pilink_stream_setpoint(int dev, struct pilink_stream_s *stream)
{
    unsigned char buf[200];
    struct  pilink_pilot_setpoint_s psp;
    struct  pilink_setpoint_stream_s *sp_stream = (struct pilink_setpoint_stream_s *)stream;  // cppcheck-suppress misra-c2012-11.3
    struct  controller_setpoint_s sp_data;
        
    if(sp_stream->setpoint_id == NULL){
        sp_stream->setpoint_id = orb_subscribe(sub_setpoint);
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
            (void)vfs_write(dev,buf,len);
        }
    }
}



static void pilink_stream_actuator(int dev, struct pilink_stream_s *stream)
{
    static char sub_actuator[] = "actuator";  // cppcheck-suppress misra-c2012-7.4
    unsigned char buf[200];
    struct  pilink_pilot_actuator_s actuator;
    struct  pilink_actuator_stream_s *acs_stream = (struct pilink_actuator_stream_s *)stream;  // cppcheck-suppress misra-c2012-11.3
    struct  actuator_output_s actuator_output;
        
    if(acs_stream->actuator_id == NULL){
        acs_stream->actuator_id = orb_subscribe(sub_actuator);
    }else{
        if(orb_copy(acs_stream->actuator_id, &actuator_output, sizeof(actuator_output),0) > 0){

            for(int i = 0; i < 8; i++){
               	actuator.channel[i] = actuator_output.pwm.duty_cycle[i];
            }

            actuator.timestamp = actuator_output.timestamp;

            int len = pilink_msg_pack(buf, PILINK_BOARD_ID, PILINK_TYPE_PILOT_ACTUATOR, (unsigned char *)&actuator, sizeof(actuator));
            (void)vfs_write(dev, buf, len);
        }
    }
}


static struct pilink_imu_stream_s           imu_stream          = {{"IMU",pilink_stream_imu,20,0},NULL};  
static struct pilink_heartbeat_stream_s     heartbeat_stream    = {{"HEARTBEAT",pilink_stream_heartbeat,1000,0}};  
static struct pilink_manual_stream_s        manual_stream       = {{"MANUAL",pilink_stream_manual,100,0},NULL};  
static struct pilink_mag_stream_s           mag_stram           = {{"MAG",pilink_stream_mag,100,0},NULL};  
static struct pilink_baro_stream_s          baro_stram          = {{"BARO",pilink_stream_baro,100,0},NULL};  
static struct pilink_attitude_stream_s      att_stram           = {{"ATT",pilink_stream_att,20,0},NULL};  
static struct pilink_local_pos_stream_s     local_pos_stram     = {{"LOCALPOS",pilink_stream_local_pos,50,0},NULL};  
static struct pilink_setpoint_stream_s      setpoint_stream     = {{"SETPOINT",pilink_stream_setpoint,41,0},NULL};  
static struct pilink_actuator_stream_s      actuator_stream     = {{"ACTUATOR",pilink_stream_actuator,40,0},NULL};  
static struct pilink_pos_est_info_stream_s  pos_est_stream      = {{"POS_EST",pilink_stream_pos_est_info,20,0},NULL};  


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
