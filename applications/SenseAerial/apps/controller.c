#include "controller.h"
#include "litos.h"
#include "uorb.h"
#include "param.h"
#include "mc_att_control.h"
#include "mc_pos_control.h"
#include "imu.h"
#include "attitude_estimator.h"
#include "position_estimator.h"
#include "hrtimer.h"
#include "lsh.h"
#include "string.h"
#include "board.h"
#include "events.h"
#include "system.h"
#include "vector.h"



struct mc_controller_s{
    struct mc_att_controller_s att_controller;
    struct mc_pos_controller_s pos_controller;
    
    struct controller_mode_s   control_mode;
    struct controller_setpoint_s setpoint_input;
    struct controller_setpoint_s setpoint;
    
    struct imu_data_s imu;
    struct attitude_s att;
    struct inav_local_pos_s pos;
    
    orb_id_t param_id;
    orb_id_t control_mode_id;
    orb_id_t control_setpoint_id;
    orb_id_t imu_data_id;
    orb_id_t attitude_id;
    orb_id_t local_pos_id;
};  

void mc_controller_init(struct mc_controller_s *controller)
{ 
    struct mc_att_controller_param_s att_param;
    
    memset(controller,0x00,sizeof(struct mc_controller_s));
    
    mc_att_controller_init(&controller->att_controller,500.f);
    
    controller->param_id            = orb_subscribe("param_update");
    controller->control_mode_id     = orb_subscribe("control_mode");
    controller->control_setpoint_id = orb_subscribe("fmode_setpoint");
    controller->imu_data_id         = orb_subscribe("imu");
    controller->attitude_id         = orb_subscribe("attitude");
    controller->local_pos_id        = orb_subscribe("local_pos");
    
    param_set(ATT_ROLL_P_NAME,  ATT_ROLL_P_VAL);
    param_set(ATT_PITCH_P_NAME, PITCH_ROLL_P_VAL);
    param_set(ATT_YAW_P_NAME,   YAW_ROLL_P_VAL);
    
    param_set(RATE_ROLL_P_NAME,RATE_ROLL_P_VAL);
    param_set(RATE_ROLL_I_NAME,RATE_ROLL_I_VAL);
    param_set(RATE_ROLL_D_NAME,RATE_ROLL_D_VAL);
    param_set(RATE_ROLL_DW_NAME,RATE_ROLL_DW_VAL);
    param_set(RATE_ROLL_IMAX_NAME,RATE_ROLL_IMAX_VAL);
    param_set(RATE_PITCH_P_NAME,RATE_PITCH_P_VAL);
    param_set(RATE_PITCH_I_NAME,RATE_PITCH_I_VAL);
    param_set(RATE_PITCH_D_NAME,RATE_PITCH_D_VAL);
    param_set(RATE_PITCH_DW_NAME,RATE_PITCH_DW_VAL);
    param_set(RATE_PITCH_IMAX_NAME,RATE_PITCH_IMAX_VAL);
    
    param_set(RATE_YAW_P_NAME,RATE_YAW_P_VAL);
    param_set(RATE_YAW_I_NAME,RATE_YAW_I_VAL);
    param_set(RATE_YAW_D_NAME,RATE_YAW_D_VAL);
    param_set(RATE_YAW_DW_NAME,RATE_YAW_DW_VAL);  
    param_set(RATE_YAW_IMAX_NAME,RATE_YAW_IMAX_VAL);
    
    param_set(POS_XY_P_NAME,POS_XY_P);
    param_set(POS_Z_P_NAME,POS_Z_P);
    
    param_set(VEL_XY_P_NAME,VEL_XY_P);
    param_set(VEL_XY_I_NAME,VEL_XY_I);
    param_set(VEL_XY_D_NAME,VEL_XY_D);
    param_set(VEL_XY_DW_NAME,VEL_XY_DW);
    param_set(VEL_XY_IMAX_NAME,VEL_XY_IMAX);
    
    param_set(VEL_Z_P_NAME,VEL_Z_P);
    param_set(VEL_Z_I_NAME,VEL_Z_I);
    param_set(VEL_Z_D_NAME,VEL_Z_D);
    param_set(VEL_Z_DW_NAME,VEL_Z_DW);   
    param_set(VEL_Z_IMAX_NAME,VEL_Z_IMAX);
    
    att_param.att_max.data[0] = MANUAL_ATT_MAX;
    att_param.att_max.data[1] = MANUAL_ATT_MAX;
    att_param.rate_max.data[0] = 3.f;
    att_param.rate_max.data[1] = 3.f;
    att_param.rate_max.data[2] = 3.f;
    mc_att_controller_param_set(&controller->att_controller,&att_param);
}


void mc_controller_param_update(struct mc_controller_s *controller,bool force_update)
{
    struct param_update_s param_update;
    struct pid_param_s  pid_params;

    struct mc_pos_controller_param_s pos_param;
    
    pos_param.acc_sp_max = 2.f,
    pos_param.vel_sp_max[0] = 2.0f;
    pos_param.vel_sp_max[1] = 2.0f;
    pos_param.vel_sp_max[2] = 2.0f;
    
    if((orb_copy(controller->param_id,&param_update,sizeof(param_update),0) > 0) || force_update){
        pid_param_deinit(&pid_params);
        param_get(ATT_ROLL_P_NAME,&pid_params.kp);
        mc_att_controller_att_pid_set(&controller->att_controller,0,&pid_params);
        param_get(ATT_PITCH_P_NAME,&pid_params.kp);
        mc_att_controller_att_pid_set(&controller->att_controller,1,&pid_params);
        param_get(ATT_YAW_P_NAME,&pid_params.kp);
        mc_att_controller_att_pid_set(&controller->att_controller,2,&pid_params);
        
        param_get(RATE_ROLL_P_NAME,&pid_params.kp);
        param_get(RATE_ROLL_I_NAME,&pid_params.ki);
        param_get(RATE_ROLL_D_NAME,&pid_params.kd);
        param_get(RATE_ROLL_DW_NAME,&pid_params.kd_weight);
        param_get(RATE_ROLL_IMAX_NAME,&pid_params.ki_max);
        pid_params.ki_min = - pid_params.ki_max;
        mc_att_controller_attrate_pid_set(&controller->att_controller,0,&pid_params);
        
        param_get(RATE_PITCH_P_NAME,&pid_params.kp);
        param_get(RATE_PITCH_I_NAME,&pid_params.ki);
        param_get(RATE_PITCH_D_NAME,&pid_params.kd);
        param_get(RATE_PITCH_DW_NAME,&pid_params.kd_weight);
        param_get(RATE_PITCH_IMAX_NAME,&pid_params.ki_max);
        pid_params.ki_min = - pid_params.ki_max;
        mc_att_controller_attrate_pid_set(&controller->att_controller,1,&pid_params);
        
        param_get(RATE_YAW_P_NAME,&pid_params.kp);
        param_get(RATE_YAW_I_NAME,&pid_params.ki);
        param_get(RATE_YAW_D_NAME,&pid_params.kd);
        param_get(RATE_YAW_DW_NAME,&pid_params.kd_weight);
        param_get(RATE_YAW_IMAX_NAME,&pid_params.ki_max);
        pid_params.ki_min = - pid_params.ki_max;
        mc_att_controller_attrate_pid_set(&controller->att_controller,2,&pid_params);
        
        pid_param_deinit(&pid_params);
        param_get(POS_XY_P_NAME,&pid_params.kp);
        mc_pos_controller_pos_pid_set(&controller->pos_controller,0,&pid_params);
        mc_pos_controller_pos_pid_set(&controller->pos_controller,1,&pid_params);
        param_get(POS_Z_P_NAME,&pid_params.kp);
        mc_pos_controller_pos_pid_set(&controller->pos_controller,2,&pid_params);
        
        param_get(VEL_XY_P_NAME,&pid_params.kp);
        param_get(VEL_XY_I_NAME,&pid_params.ki);
        param_get(VEL_XY_D_NAME,&pid_params.kd);
        param_get(VEL_XY_DW_NAME,&pid_params.kd_weight);
        param_get(VEL_XY_IMAX_NAME,&pid_params.ki_max);
        pid_params.ki_min = - pid_params.ki_max;
        mc_pos_controller_vel_pid_set(&controller->pos_controller,0,&pid_params);
        mc_pos_controller_vel_pid_set(&controller->pos_controller,1,&pid_params);
        
        param_get(VEL_Z_P_NAME,&pid_params.kp);
        param_get(VEL_Z_I_NAME,&pid_params.ki);
        param_get(VEL_Z_D_NAME,&pid_params.kd);
        param_get(VEL_Z_DW_NAME,&pid_params.kd_weight);
        param_get(VEL_Z_IMAX_NAME,&pid_params.ki_max);
        pid_params.ki_min = - pid_params.ki_max;
        mc_pos_controller_vel_pid_set(&controller->pos_controller,2,&pid_params);

        mc_pos_controller_param_set(&controller->pos_controller,&pos_param);
    }
}

void mc_controller_att_reset(struct mc_controller_s *controller)
{
    mc_att_controller_reinit(&(controller->att_controller));
}

void mc_controller_pos_reset(struct mc_controller_s *controller)
{
    mc_pos_controller_reinit(&(controller->pos_controller));
}

void mc_controller_update(struct mc_controller_s *controller,float dt)
{
    int i;
    
    struct vector3f_s att;
    struct vector3f_s setpoint;
    
    orb_copy(controller->control_mode_id,&controller->control_mode,sizeof(controller->control_mode),0);
    orb_copy(controller->control_setpoint_id,&controller->setpoint_input,sizeof(controller->setpoint_input),0);

    controller->setpoint.timestamp = controller->setpoint_input.timestamp;

    if(orb_copy(controller->local_pos_id,&controller->pos,sizeof(controller->pos),0) > 0){
        mc_pos_controller_pos_fb_set(&controller->pos_controller,controller->pos.pos);
        mc_pos_controller_vel_fb_set(&controller->pos_controller,controller->pos.vel);
    }
    
    /* update pos feedback here */
    
    if(orb_copy(controller->attitude_id,&controller->att,sizeof(controller->att),0) > 0){
        att = controller->att.eulur;
        mc_att_controller_att_fb_set(&controller->att_controller,att);
        mc_pos_controller_att_set(&controller->pos_controller,controller->att.q);
    }
    
    if(orb_copy(controller->imu_data_id,&controller->imu,sizeof(controller->imu),0) > 0){
        mc_att_controller_attrate_fb_set(&controller->att_controller,controller->imu.gyro);
    }
    
    controller->setpoint.pos = controller->setpoint_input.pos;
    mc_pos_controller_pos_sp_set(&controller->pos_controller,controller->setpoint.pos);

    mc_pos_controller_pos_update(&controller->pos_controller,dt);
    
    mc_pos_controller_vel_sp_get(&controller->pos_controller,&setpoint);
    
    for(i = 0; i < 3; i++){
        if(controller->control_mode.vel_source[i] == SETPOINT_SOURCE_CONTROLLER){
            controller->setpoint.vel.data[i] = setpoint.data[i];
        }else{
            controller->setpoint.vel.data[i] = controller->setpoint_input.vel.data[i];
        }
    }
    
    mc_pos_controller_vel_sp_set(&controller->pos_controller,controller->setpoint.vel);
    mc_pos_controller_vel_update(&controller->pos_controller,dt);
    
    mc_pos_controller_output_get(&controller->pos_controller,&setpoint);
    
    for(i = 0; i < 2; i++){
        if(controller->control_mode.att_source[i] == SETPOINT_SOURCE_CONTROLLER){
            controller->setpoint.att.data[i] = setpoint.data[i];
        }else{
            controller->setpoint.att.data[i] = controller->setpoint_input.att.data[i];
        }
    }
    
    if(controller->control_mode.force_source[2] == SETPOINT_SOURCE_CONTROLLER){
        controller->setpoint.force.data[2] = -setpoint.data[2];
    }else{
        controller->setpoint.force.data[2] = -controller->setpoint_input.force.data[2];
    }
    
    controller->setpoint.att.data[2] = controller->setpoint_input.att.data[2];
    
    mc_att_controller_att_sp_set(&controller->att_controller,controller->setpoint.att);
    mc_att_controller_att_update(&controller->att_controller,dt);
    mc_att_controller_attrate_sp_get(&controller->att_controller,&setpoint);
    
    for(i = 0; i < 3; i++){
        if(controller->control_mode.rate_source[i] == SETPOINT_SOURCE_CONTROLLER){
            controller->setpoint.rate.data[i] = setpoint.data[i];
        }else{
            controller->setpoint.rate.data[i] = controller->setpoint_input.rate.data[i];
        }
    }
    mc_att_controller_attrate_sp_set(&controller->att_controller,controller->setpoint.rate);
    mc_att_controller_rate_update(&controller->att_controller,dt);
    mc_att_controller_output_get(&controller->att_controller,&setpoint);
    
    for(i = 0; i < 3; i++){
        if(controller->control_mode.torque_source[i] == SETPOINT_SOURCE_CONTROLLER){
            controller->setpoint.torque.data[i] = setpoint.data[i];
        }else{
            controller->setpoint.torque.data[i] = controller->setpoint_input.torque.data[i];
        }
    }
}


void controller_thread(void *argv)
{
    uint64_t timestamp_last,now;
    float  dt;
    int eparam;
    struct mc_controller_s controller;
    
    orb_topic_t control_setpoint_id = orb_advertise("setpoint",sizeof(struct controller_setpoint_s));
    
    timestamp_last = hrtimer_get_us();
    mc_controller_init(&controller);
    mc_controller_param_update(&controller,true);
    while(1){
        now = hrtimer_get_us();
        dt  = (float)(now - timestamp_last) * 1e-6f;
        timestamp_last = now;

        if(event_recv("CTRL ATT RESET",&eparam)){
            mc_controller_att_reset(&controller);
            event_delete("CTRL ATT RESET");
        }

        if(event_recv("CTRL POS RESET",&eparam)){
            mc_controller_pos_reset(&controller);
            event_delete("CTRL POS RESET");
        }

        if(event_recv("CTRL THR RESET",&eparam)){
            if(eparam < 0 || eparam > 100){
                eparam = 0;
            }
            struct vector3f_s output = vector3f_init(0,0,(float)eparam);
            mc_pos_controller_output_set(&controller.pos_controller,output);
            event_delete("CTRL THR RESET");
        }
        
        mc_controller_param_update(&controller,false);
        mc_controller_update(&controller,dt);
        
        orb_publish(control_setpoint_id,&controller.setpoint,sizeof(struct controller_setpoint_s));
        lt_msleep(2);
    }
}

void controller_start(void)
{
    lt_thread_create(controller_thread,(char *)"controller",1024,NULL,20);
}

int controller_main(int argc,char *argv[])
{
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("starting controller\r\n");
        controller_start();
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}

