#ifndef _QUATERNION_H_
#define _QUATERNION_H_


#include <vector.h>

struct axis_angle_s{
    float ax;
    float ay;
    float az;
    float angle;
};

struct quaternion_s{
    float w;
    float x;
    float y;
    float z;
};


struct quaternion_s Q_init(float w, float x, float y, float z);
struct quaternion_s Q_from_axis_angle(struct axis_angle_s a);

struct vector3f_s   Q_to_eulur(struct quaternion_s q);
struct quaternion_s Q_from_eulur(struct vector3f_s e);

struct matrix3f_s   Q_to_matrix(struct quaternion_s q);
struct quaternion_s Q_from_matrix(struct matrix3f_s r);

float Q_length(struct quaternion_s q);

/* construct a quaternion q, q = a * b */
struct quaternion_s Q_multiply(struct quaternion_s a,struct quaternion_s b);
struct quaternion_s Q_normlize(struct quaternion_s q);
struct quaternion_s Q_conjufate(struct quaternion_s q);
struct quaternion_s Q_inverse(struct quaternion_s q);
struct quaternion_s Q_update_by_omega(struct quaternion_s q,struct vector3f_s w,float dt);
struct vector3f_s   Q_rotate(struct vector3f_s src,struct quaternion_s q);

/* construct a quaternion, which means a rotate from src to dst */
struct quaternion_s Q_from_two_vectors( struct vector3f_s src, struct vector3f_s dst);
struct quaternion_s Q_update_by_omega(struct quaternion_s src,struct vector3f_s w,float dt);

#endif
