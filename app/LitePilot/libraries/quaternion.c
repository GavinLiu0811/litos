#include "quaternion.h"
#include <math.h>

struct quaternion_s Q_from_axis_angle(struct axis_angle_s a)
{
    struct quaternion_s ret;
    ret.w = cosf(a.angle * 0.5f);
    ret.x = a.ax * sinf(a.angle * 0.5f);
    ret.y = a.ay * sinf(a.angle * 0.5f);
    ret.z = a.az * sinf(a.angle * 0.5f);
    return ret;
}

struct eulur_s Q_to_eulur(struct quaternion_s q)
{
    struct eulur_s e;
    e.roll  = atan2f(2.0f * (q.w * q.x + q.y * q.z), 1.0f - 2.0f * (q.x * q.x + q.y * q.y));
	e.pitch = asinf(2.0f * (q.w * q.y  - q.z * q.x));
	e.yaw   = atan2f(2.0f * (q.w * q.z + q.x * q.y ), 1.0f - 2.0f * (q.y  * q.y  + q.z * q.z));
    return e;
}

struct quaternion_s Q_from_eulur(struct eulur_s e)
{
    struct quaternion_s ret;
    double cosPhi_2 = cos((double)(e.roll) / 2.0);
	double sinPhi_2 = sin((double)(e.roll) / 2.0);
	double cosTheta_2 = cos((double)(e.pitch) / 2.0);
	double sinTheta_2 = sin((double)(e.pitch) / 2.0);
	double cosPsi_2 = cos((double)(e.yaw) / 2.0);
	double sinPsi_2 = sin((double)(e.yaw) / 2.0);

	ret.w = (float)(cosPhi_2 * cosTheta_2 * cosPsi_2 + sinPhi_2 * sinTheta_2 * sinPsi_2);
	ret.x = (float)(sinPhi_2 * cosTheta_2 * cosPsi_2 - cosPhi_2 * sinTheta_2 * sinPsi_2);
	ret.y = (float)(cosPhi_2 * sinTheta_2 * cosPsi_2 + sinPhi_2 * cosTheta_2 * sinPsi_2);
	ret.z = (float)(cosPhi_2 * cosTheta_2 * sinPsi_2 - sinPhi_2 * sinTheta_2 * cosPsi_2);
    return ret;
}

float Q_length(struct quaternion_s q)
{
    return sqrt(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z);
}

struct quaternion_s Q_normlize(struct quaternion_s src)
{
    float len;
    struct quaternion_s dst;
    
    len = Q_length(src);

    dst.w = src.w / len;
    dst.x = src.x / len;
    dst.y = src.y / len;
    dst.z = src.z / len;
    
    return dst;
}

struct quaternion_s Q_conjufate(struct quaternion_s src)
{
    struct quaternion_s dst;
    
    dst.w =  src.w;
    dst.x = -src.x;
    dst.y = -src.y;
    dst.z = -src.z;
    
    return dst;
}

struct quaternion_s Q_inverse(struct quaternion_s src)
{
    float len;
    struct quaternion_s qc;
    struct quaternion_s dst;


    len = Q_length(src);
    qc  = Q_conjufate(src);

    dst.w = qc.w / len;
    dst.x = qc.x / len;
    dst.y = qc.y / len;
    dst.z = qc.z / len;
    return dst;
}

struct quaternion_s Q_multiply(struct quaternion_s a,struct quaternion_s b)
{
    struct quaternion_s ret;
    ret.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    ret.x = a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y;
    ret.y = a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x;
    ret.z = a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w;
    return ret;
}

struct vector3f_s  Q_rotate(struct vector3f_s src,struct quaternion_s q)
{
    struct vector3f_s ret;
    struct quaternion_s qv;
    struct quaternion_s qi;
    struct quaternion_s qm;

    // construct qv = [ 0,v[0],v[1],v[2] ]
    qv.w = 0.f;
    qv.x = src.x;
    qv.y = src.y;
    qv.z = src.z;

    qi = Q_inverse(q);         // calc q.inverse
    qm = Q_multiply(qv,qi);  // qm = qv * q.inverse
    qm = Q_multiply(q,qm);   // qm = q * qm

    ret.x = qm.x;
    ret.y = qm.y;
    ret.z = qm.z;
    return ret;
}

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

struct vector3f_s  vector3f_scale(struct vector3f_s src,float scale)
{
    struct vector3f_s dst;
    
    dst.x = src.x * scale;
    dst.y = src.y * scale;
    dst.z = src.z * scale;
    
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

struct quaternion_s Q_from_two_vectors( struct vector3f_s src, struct vector3f_s dst)
{
    struct quaternion_s ret;
    
    struct vector3f_s cr = vector3f_cross(src,dst);
    const float dt = vector3f_dot(src,dst);
    
    if (vector3f_length(cr) < 1e-5f && dt < 0) {
        // handle corner cases with 180 degree rotations
        // if the two vectors are parallel, cross product is zero
        // if they point opposite, the dot product is negative
        cr = vector3f_abs(src);
        if (cr.x < cr.y) {
            if (cr.x < cr.z) {
                cr.x = 1; 
                cr.y = 0;
                cr.z = 0;
            } else {
                cr.x = 0; 
                cr.y = 0;
                cr.z = 1;
            }
        } else {
            if (cr.y < cr.z) {
                cr.x = 0; 
                cr.y = 1;
                cr.z = 0;
            } else {
                cr.x = 0; 
                cr.y = 0;
                cr.z = 1;
            }
        }
        ret.w = 0;
        cr = vector3f_cross(src,cr);
    } else {
        // normal case, do half-way quaternion solution
        ret.w = dt + sqrt(vector3f_dot(src,src) * vector3f_dot(dst,dst));
    }
    
    ret.x = cr.x;
    ret.y = cr.y;
    ret.z = cr.z;

    return Q_normlize(ret);
}


struct quaternion_s Q_update_by_omega(struct quaternion_s src,struct vector3f_s w,float dt)
{
    struct quaternion_s dst;
    
    w = vector3f_scale(w,0.5f * dt);
    dst = src;
    
    dst.w += (-src.x * w.x - src.y * w.y - src.z * w.z);
    dst.x += ( src.w * w.x + src.y * w.z - src.z * w.y);
    dst.y += ( src.w * w.y - src.x * w.z + src.z * w.x);
    dst.z += ( src.w * w.z + src.x * w.y - src.y * w.x);
    
    return dst;
}
