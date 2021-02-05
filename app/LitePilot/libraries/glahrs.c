#include "glahrs.h"
#include "mathlib.h"
#include "lsh.h"

void glahrs_init(struct glahrs_estimator_s *est,struct vector3f_s acc,struct vector3f_s mag)
{
    
    struct quaternion_s q_rp;
    struct quaternion_s q_y;
    struct eulur_s      e;
    struct eulur_s      e_y;
    
    vector3f_init(&est->gravity,0.f,0.f,9.8f);
    vector3f_init(&est->mag_north,350.f,0.f,0.f);
    
    q_rp = Q_from_two_vectors(acc,est->gravity);
    q_y  = Q_from_two_vectors(mag,est->mag_north);
    
    e   = Q_to_eulur(q_rp);
    e_y = Q_to_eulur(q_y);
    
    e.yaw = e_y.yaw;

    est->qatt = Q_from_eulur(e);
    est->inited = true;
}

void glahrs_update(struct glahrs_estimator_s *est,float dt)
{
    struct quaternion_s qmeasure;
    struct quaternion_s qpredict;
    struct quaternion_s qerrors;
    struct eulur_s      e_qr;

    qmeasure = Q_from_two_vectors(est->accel,est->gravity);
    qpredict = Q_update_by_omega(est->qatt,est->gyro,dt);
    
    qerrors  = Q_multiply(qmeasure,Q_inverse(qpredict));

    lsh_printf("eulur:%6.2f %6.2f %6.2f\r\n",e_qr.roll * 57.29f,e_qr.pitch * 57.29f,e_qr.yaw * 57.29f);
}

void glahrs_set_eular(struct glahrs_estimator_s *est,struct eulur_s e)
{
    est->qatt = Q_from_eulur(e);
}

void glahrs_apply_acc(struct glahrs_estimator_s *est,struct vector3f_s acc)
{
    est->accel = acc;
}

void glahrs_apply_gyro(struct glahrs_estimator_s *est,struct vector3f_s gyro)
{
    est->gyro = gyro;
}

void glahrs_apply_mag(struct glahrs_estimator_s *est,struct vector3f_s mag)
{
    est->magnetic = mag;
}

