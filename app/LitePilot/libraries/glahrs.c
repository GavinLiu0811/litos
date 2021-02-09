#include "glahrs.h"
#include "mathlib.h"
#include <string.h>

void glahrs_init(struct glahrs_estimator_s *est,struct vector3f_s acc,struct vector3f_s mag)
{
    struct quaternion_s q_rp;
    struct quaternion_s q_y;
    struct eulur_s      e;
    struct eulur_s      e_y;
    
    struct vector3f_s gravity;
    struct vector3f_s north;
    
    memset(est,0x00,sizeof(struct glahrs_estimator_s));
    
    gravity = vector3f_init(0.f,0.f,-9.8f);
    north   = vector3f_init(350.f,0.f,0.f);
    
    q_rp = Q_from_two_vectors(acc,gravity);
    q_y  = Q_from_two_vectors(mag,north);
    
    e   = Q_to_eulur(q_rp);
    e_y = Q_to_eulur(q_y);
    
    e.yaw = e_y.yaw;

    est->q = Q_from_eulur(e);
    est->inited = true;
    
    est->param_w_corr = GLAHRS_W_CORR_DEFAULT;
	est->param_w_bias = GLAHRS_W_BIAS_DEFAULT;
}

void glahrs_update(struct glahrs_estimator_s *est,float dt)
{
    struct vector3f_s gravity;
    struct vector3f_s north;
    
    struct vector3f_s acc_err;
    struct vector3f_s mag_err;
    struct vector3f_s corr ;
 
    if(est->gyro_updated == true){         
        if(est->acc_updated == true && vector3f_length(est->accel) > 0.1f){
            gravity = vector3f_init(0,0,1.f);
            gravity = Q_rotate(gravity,Q_inverse(est->q));
            
            est->accel = vector3f_normlize(est->accel);
            
            acc_err = vector3f_cross(gravity,est->accel);
            est->acc_updated = false;
        }else{
            acc_err = vector3f_init(0,0,0);
        }
        
        if(est->mag_updated && vector3f_length(est->magnetic) > 0.1f){
            north = vector3f_init(1.f,0,0.f);
            north = Q_rotate(north,Q_inverse(est->q));
            
            est->magnetic = vector3f_normlize(est->magnetic);
            
            mag_err = vector3f_cross(est->magnetic,north);
            est->mag_updated = false;
        }else{
            mag_err = vector3f_init(0,0,0);
        }
        
        /* mag is only used to correct yaw */
        acc_err.data[2] += mag_err.data[2];
        
        est->gyro_bias = vector3f_add(est->gyro_bias,vector3f_scale(acc_err,est->param_w_bias * dt));
        corr = vector3f_add(est->gyro,est->gyro_bias);
        corr = vector3f_add(corr,vector3f_scale(acc_err,est->param_w_corr));
        
        est->q = Q_update_by_omega(est->q,corr,dt);
        est->q = Q_normlize(est->q);
        est->eulur = Q_to_eulur(est->q);
        est->gyro  = corr;

        est->gyro_updated = false;
    }
}

void glahrs_set_eular(struct glahrs_estimator_s *est,struct eulur_s e)
{
    est->q = Q_from_eulur(e);
}

void glahrs_apply_acc(struct glahrs_estimator_s *est,struct vector3f_s acc)
{
    est->accel = acc;
    est->acc_updated = true;
}

void glahrs_apply_gyro(struct glahrs_estimator_s *est,struct vector3f_s gyro)
{
    est->gyro = gyro;
    est->gyro_updated = true;
}

void glahrs_apply_mag(struct glahrs_estimator_s *est,struct vector3f_s mag)
{
    est->magnetic = mag;
    est->mag_updated = true;
}

