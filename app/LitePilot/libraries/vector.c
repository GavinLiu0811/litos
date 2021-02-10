#include "vector.h"
#include <math.h>

struct vector3f_s  vector3f_from_array(float array[3])
{
    struct vector3f_s ret;
    
    for(int i = 0;i < 3;i++){
        ret.data[i] = array[i];
    }
    
    return ret;
}

struct vector3f_s  vector3f_init(float x,float y,float z)
{
    struct vector3f_s ret;
    
    ret.data[0] = x;
    ret.data[1] = y;
    ret.data[2] = z;
    
    return ret;
}

struct vector3f_s  vector3f_scale(struct vector3f_s src,float scale)
{
    struct vector3f_s dst;
    
    for(int i = 0;i < 3;i++){
        dst.data[i] = src.data[i] * scale;
    }
    
    return dst;
}

struct vector3f_s  vector3f_normlize(struct vector3f_s src)
{
    float len;
    struct vector3f_s dst;
    
    len = vector3f_length(src);
    
    for(int i = 0;i < 3;i++){
        dst.data[i] = src.data[i] / len;
    }
    
    return dst;
}

struct vector3f_s  vector3f_add(struct vector3f_s a,struct vector3f_s b)
{
    struct vector3f_s dst;
    
    dst.data[0] = a.data[0] + b.data[0];
    dst.data[1] = a.data[1] + b.data[1];
    dst.data[2] = a.data[2] + b.data[2];
    
    return dst;
}

struct vector3f_s  vector3f_minus(struct vector3f_s a,struct vector3f_s b)
{
    struct vector3f_s dst;
    
    dst.data[0] = a.data[0] - b.data[0];
    dst.data[1] = a.data[1] - b.data[1];
    dst.data[2] = a.data[2] - b.data[2];
    
    return dst;
}

struct vector3f_s  vector3f_cross(struct vector3f_s a,struct vector3f_s b)
{
    struct vector3f_s ret;
    
    ret.data[0] = a.data[1] * b.data[2] - a.data[2] * b.data[1];
    ret.data[1] = a.data[2] * b.data[0] - a.data[0] * b.data[2];
    ret.data[2] = a.data[0] * b.data[1] - a.data[1] * b.data[0];
    
    return ret;
}

float  vector3f_dot(struct vector3f_s a,struct vector3f_s b)
{
    return a.data[0] * b.data[0] + a.data[1] * b.data[1] + a.data[2] * b.data[2];
}

float  vector3f_length(struct vector3f_s a)
{
    return sqrtf(vector3f_dot(a,a));
}

struct vector3f_s  vector3f_abs(struct vector3f_s a)
{
    struct vector3f_s ret;

    ret.data[0] = fabs(a.data[0]);
    ret.data[1] = fabs(a.data[1]);
    ret.data[2] = fabs(a.data[2]);
    
    return ret;
}
