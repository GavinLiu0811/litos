#include "glahrs.h"
#include <string.h>
#include "glahrs.h"
//#include "mathlib.h"
#include "math.h"
#include <string.h>


struct matrix3f_s glahrs_initial_alignment(struct vector3f_s acc, struct vector3f_s mag)
{
	struct vector3f_s vb[3];
	struct vector3f_s vn[3];

	vb[0] = vector3f_normlize(acc);
	vb[1] = vector3f_normlize(mag);
	vb[2] = vector3f_normlize( vector3f_cross(mag, acc) ) ;

	vn[0] = vector3f_normlize( vector3f_init( 0, 0, -9.8f) );
	vn[1] = vector3f_normlize( vector3f_init( 350, 0, 0) );
	vn[2] = vector3f_normlize( vector3f_cross(vn[1], vn[0]) );

	struct matrix3f_s mb, mn;

	for( int i = 0; i < 3; i++){
		for( int j = 0; j < 3; j++){
			mb.data[i][j] = vb[j].data[i];
			mn.data[i][j] = vn[j].data[i];
		}
	}

	return matrix3f_multiply( mn, matrix3f_inverse( mb) );
}


void glahrs_init(struct glahrs_estimator_s *est,struct vector3f_s acc,struct vector3f_s mag)
{    
    memset(est,0x00,sizeof(struct glahrs_estimator_s));
    
    struct matrix3f_s Ratt = glahrs_initial_alignment(acc, mag);

    est->q      = Q_from_matrix(Ratt);
    est->eulur  = Q_to_eulur(est->q);
    est->inited = true;
    
    est->param_w_corr = GLAHRS_W_CORR_DEFAULT;
	est->param_w_bias = GLAHRS_W_BIAS_DEFAULT;
}

void glahrs_update(struct glahrs_estimator_s *est,float dt)
{
    struct vector3f_s gravity;
    struct vector3f_s mag_earth;
    
    struct vector3f_s acc_corr;
    struct vector3f_s mag_corr;
    struct vector3f_s corr ;
 
    if(est->gyro_updated == true){         
        if(est->acc_updated == true && vector3f_length(est->accel) > 0.1f){
            gravity = vector3f_init(0,0,1.f);
            gravity = Q_rotate(gravity,Q_inverse(est->q));
            est->accel = vector3f_normlize(est->accel);
            
            acc_corr = vector3f_cross(gravity,est->accel);
            est->acc_updated = false;
        }else{
            acc_corr = vector3f_init(0,0,0);
        }
        
        float mlen = vector3f_length(est->magnetic);
        if(est->mag_updated && mlen  > 0.1f){
            est->magnetic = vector3f_normlize(est->magnetic);
            mag_earth = vector3f_init(1.f,0.f,0.f);
            mag_earth = Q_rotate(mag_earth,Q_inverse(est->q));
            struct quaternion_s qerr = Q_from_two_vectors(est->magnetic,mag_earth);
            struct vector3f_s eerr = Q_to_eulur(qerr);
            //mag_corr = Q_rotate(vector3f_init(0.0f, 0.0f, eerr.yaw),Q_inverse(est->q));

            mag_corr = vector3f_init(0.f,0.f,eerr.data[2] * 10.f);

            est->mag_updated = false;

        }else{
            mag_corr = vector3f_init(0,0,0);
        }
        
        /* mag is only used to correct yaw */

        acc_corr = vector3f_add(acc_corr,mag_corr);
        
        est->gyro_bias = vector3f_add(est->gyro_bias,vector3f_scale(acc_corr,est->param_w_bias * dt));
        corr = vector3f_add(est->gyro,est->gyro_bias);
        corr = vector3f_add(corr,vector3f_scale(acc_corr,est->param_w_corr));
        
        est->q = Q_update_by_omega(est->q,corr,dt);
        est->q = Q_normlize(est->q);
        est->eulur = Q_to_eulur(est->q);
        est->gyro  = corr;

        est->gyro_updated = false;
    }
}

void glahrs_set_eular(struct glahrs_estimator_s *est, struct vector3f_s e)
{
    est->q = Q_from_eulur(e);
}

void glahrs_apply_acc(struct glahrs_estimator_s *est, struct vector3f_s acc)
{
    est->accel = acc;
    est->acc_updated = true;
}

void glahrs_apply_gyro(struct glahrs_estimator_s *est, struct vector3f_s gyro)
{
    est->gyro = gyro;
    est->gyro_updated = true;
}

void glahrs_apply_mag(struct glahrs_estimator_s *est, struct vector3f_s mag)
{
    est->magnetic = mag;
    est->mag_updated = true;
}

struct matrix3f_s glahrs_att_edn_to_ned(struct matrix3f_s Redn)
{
    struct matrix3f_s Re2n = {{0,0,1,1,0,0,0,1,0}};

    struct vector3f_s gravity_in_edn       = vector3f_init(0, -9.8f, 0);
    struct vector3f_s magnetic_in_edn      = vector3f_init(0, 0, 350);

    struct vector3f_s gravity_in_edn_body  = matrix3f_rotate( matrix3f_transpose(Redn), gravity_in_edn);
    struct vector3f_s magnetic_in_edn_body = matrix3f_rotate( matrix3f_transpose(Redn), magnetic_in_edn);

    struct vector3f_s gravity_in_ned_body  = matrix3f_rotate(Re2n, gravity_in_edn_body);
    struct vector3f_s magnetic_in_ned_body = matrix3f_rotate(Re2n, magnetic_in_edn_body);

    return glahrs_initial_alignment(gravity_in_ned_body, magnetic_in_ned_body);
}

struct matrix3f_s glahrs_att_ned_to_edu(struct matrix3f_s Rned)
{
    struct matrix3f_s Rn2e = {{0,1,0,0,0,1,1,0,0}};

    struct vector3f_s gravity_in_ned       = vector3f_init(0, 0, -9.8);
    struct vector3f_s magnetic_in_ned      = vector3f_init(350, 0, 0);

    struct vector3f_s gravity_in_ned_body  = matrix3f_rotate( matrix3f_transpose(Rned), gravity_in_ned);
    struct vector3f_s magnetic_in_ned_body = matrix3f_rotate( matrix3f_transpose(Rned), magnetic_in_ned);

    struct vector3f_s gravity_in_edn_body  = matrix3f_rotate( Rn2e, gravity_in_ned_body);
    struct vector3f_s magnetic_in_edn_body = matrix3f_rotate( Rn2e, magnetic_in_ned_body);

    struct vector3f_s vb[3];
    struct vector3f_s vn[3];

    vb[0] = vector3f_normlize( gravity_in_edn_body );
    vb[1] = vector3f_normlize( magnetic_in_edn_body );
    vb[2] = vector3f_normlize( vector3f_cross(vb[1], vb[0]) );

    vn[0] = vector3f_normlize( vector3f_init( 0, -9.8f, 0) );
    vn[1] = vector3f_normlize( vector3f_init( 0, 0, 350)   );
    vn[2] = vector3f_normlize( vector3f_cross( vn[1], vn[0]) );

    struct matrix3f_s mb, mn;

    for( int i = 0; i < 3; i++){
        for( int j = 0; j < 3; j++){
            mb.data[i][j] = vb[j].data[i];
            mn.data[i][j] = vn[j].data[i];
        }
    }

    return matrix3f_multiply( mn, matrix3f_inverse( mb ) );
}

