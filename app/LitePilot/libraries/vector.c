#include "vector.h"
#include <math.h>


void   vector3f_init(struct vector3f_s *v,float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

struct vector3f_s  vector3f_new(float x, float y, float z)
{
    struct vector3f_s ret;
    
    ret.x = x;
    ret.y = y;
    ret.z = z;
    
    return ret;
}

struct vector3f_s  vector3f_from_array(float array[3])
{
    struct vector3f_s ret;
    
    ret.x = array[0];
    ret.y = array[1];
    ret.z = array[2];
    
    return ret;
}

struct vector3f_s  vector3f_scale(struct vector3f_s src,float scale)
{
    struct vector3f_s dst;
    
    dst.x = src.x * scale;
    dst.y = src.y * scale;
    dst.z = src.z * scale;
    
    return dst;
}

struct vector3f_s  vector3f_normlize(struct vector3f_s src)
{
    float len;
    struct vector3f_s dst;
    
    len = vector3f_length(src);

    dst.x = src.x / len;
    dst.y = src.y / len;
    dst.z = src.z / len;
    
    return dst;
}

struct vector3f_s  vector3f_add(struct vector3f_s a,struct vector3f_s b)
{
    struct vector3f_s dst;
    
    dst.x = a.x + b.x;
    dst.y = a.y + b.y;
    dst.z = a.z + b.z;
    
    return dst;
}

struct vector3f_s  vector3f_cross(struct vector3f_s a,struct vector3f_s b)
{
    struct vector3f_s ret;
    
    ret.x = a.y * b.z - a.z * b.y;
    ret.y = a.z * b.x - a.x * b.z;
    ret.z = a.x * b.y - a.y * b.x;
    
    return ret;
}

float  vector3f_dot(struct vector3f_s a,struct vector3f_s b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

float  vector3f_length(struct vector3f_s a)
{
    return sqrtf(vector3f_dot(a,a));
}

struct vector3f_s  vector3f_abs(struct vector3f_s a)
{
    struct vector3f_s ret;

    ret.x = fabs(a.x);
    ret.y = fabs(a.y);
    ret.z = fabs(a.z);
    
    return ret;
}
