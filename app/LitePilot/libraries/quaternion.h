#ifndef _QUATERNION_H_
#define _QUATERNION_H_

struct axis_angle_s{
    float ax;
    float ay;
    float az;
    float angle;
};

struct eulur_s{
    float roll;
    float pitch;
    float yaw;
};

struct quaternion_s{
    float w;
    float x;
    float y;
    float z;
};

struct vector3f_s{
    float x;
    float y;
    float z;
};
void   vector3f_init(struct vector3f_s *v,float x, float y, float z);
struct vector3f_s  vector3f_new(float x, float y, float z);
struct vector3f_s  vector3f_cross(struct vector3f_s a,struct vector3f_s b);
float  vector3f_dot(struct vector3f_s a,struct vector3f_s b);
float  vector3f_length(struct vector3f_s a);
struct vector3f_s  vector3f_abs(struct vector3f_s a);

struct quaternion_s Q_from_axis_angle(struct axis_angle_s a);
struct eulur_s Q_to_eulur(struct quaternion_s q);
struct quaternion_s Q_from_eulur(struct eulur_s e);
float Q_length(struct quaternion_s q);
struct quaternion_s Q_multiply(struct quaternion_s a,struct quaternion_s b);
struct quaternion_s Q_normlize(struct quaternion_s q);
struct quaternion_s Q_conjufate(struct quaternion_s q);
struct quaternion_s Q_inverse(struct quaternion_s q);
struct quaternion_s Q_update_by_omega(struct quaternion_s q,struct vector3f_s w,float dt);
struct vector3f_s   Q_rotate(struct vector3f_s src,struct quaternion_s q);
struct quaternion_s Q_from_two_vectors( struct vector3f_s src, struct vector3f_s dst);
struct quaternion_s Q_update_by_omega(struct quaternion_s src,struct vector3f_s w,float dt);

#endif
