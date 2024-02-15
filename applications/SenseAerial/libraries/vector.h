#ifndef _VECTOR_H_
#define _VECTOR_H_


struct vector2f_s{
    float data[2];
};

struct vector2d_s{
    double data[2];
};

struct vector3d_s{
    double data[3];
};

struct vector3f_s{
    float data[3];
};



struct matrix3f_s{
    float data[3][3];
};

#ifdef __cplusplus
extern "C" {
#endif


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
float              vector3f_get_distance(struct vector3f_s a,struct vector3f_s b);

struct matrix3f_s  matrix3f_from_array(float array[9]);
struct vector3f_s  matrix3f_rotate(struct matrix3f_s r, struct vector3f_s src);
struct matrix3f_s  matrix3f_multiply(struct matrix3f_s a, struct matrix3f_s b);
struct matrix3f_s  matrix3f_scale(struct matrix3f_s src, float scale);
struct matrix3f_s  matrix3f_inverse( struct matrix3f_s src);
struct matrix3f_s  matrix3f_transpose(struct matrix3f_s src);

#ifdef __cplusplus
}
#endif

#endif
