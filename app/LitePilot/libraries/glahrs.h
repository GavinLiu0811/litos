#ifndef _GLAHRS_H_
#define _GLAHRS_H_

#include <stdbool.h>
#include "quaternion.h"


#define GLAHRS_W_CORR_DEFAULT 			0.4f
#define GLAHRS_W_BIAS_DEFAULT			0.0005f

struct glahrs_estimator_s{
	bool inited;
	struct vector3f_s accel;
    struct vector3f_s gyro;
    struct vector3f_s magnetic;
    
    struct vector3f_s gyro_bias;
    
	struct quaternion_s q;
    struct eulur_s      eulur;
    
    float param_w_bias;
    float param_w_corr;

    bool  acc_updated;
	bool  gyro_updated;
	bool  mag_updated;
};

void glahrs_init(struct glahrs_estimator_s *est,struct vector3f_s acc,struct vector3f_s mag);
void glahrs_update(struct glahrs_estimator_s *est,float dt);
void glahrs_set_eular(struct glahrs_estimator_s *est,struct eulur_s e);

void glahrs_apply_acc(struct glahrs_estimator_s *est,struct vector3f_s acc);
void glahrs_apply_gyro(struct glahrs_estimator_s *est,struct vector3f_s gyro);
void glahrs_apply_mag(struct glahrs_estimator_s *est,struct vector3f_s mag);

#endif
