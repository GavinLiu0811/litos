#ifndef _VECTOR_H_
#define _VECTOR_H_


struct vector3f_s{
    float data[3];
};

struct vector3f_s  vector3f_init(float x,float y,float z);
struct vector3f_s  vector3f_from_array(float array[3]);
struct vector3f_s  vector3f_cross(struct vector3f_s a,struct vector3f_s b);
struct vector3f_s  vector3f_abs(struct vector3f_s a);
struct vector3f_s  vector3f_scale(struct vector3f_s src,float scale);
struct vector3f_s  vector3f_add(struct vector3f_s a,struct vector3f_s b);
struct vector3f_s  vector3f_minus(struct vector3f_s a,struct vector3f_s b);
struct vector3f_s  vector3f_normlize(struct vector3f_s src);
float              vector3f_dot(struct vector3f_s a,struct vector3f_s b);
float              vector3f_length(struct vector3f_s a);

#endif
