#include "quaternion.h"
#include <math.h>

struct quaternion_s Q_init(float w, float x, float y, float z)
{
    struct quaternion_s ret;
    ret.w = w;
    ret.x = x;
    ret.y = y;
    ret.z = z;
    return ret;
}

struct quaternion_s Q_from_axis_angle(struct axis_angle_s a)
{
    struct quaternion_s ret;
    ret.w = cosf(a.angle * 0.5f);
    ret.x = a.ax * sinf(a.angle * 0.5f);
    ret.y = a.ay * sinf(a.angle * 0.5f);
    ret.z = a.az * sinf(a.angle * 0.5f);
    return ret;
}

struct vector3f_s Q_to_eulur(struct quaternion_s q)
{
    struct vector3f_s e;
    e.data[0] = atan2f(2.0f * (q.w * q.x + q.y * q.z), 1.0f - 2.0f * (q.x * q.x + q.y * q.y));
	e.data[1] = asinf(2.0f * (q.w * q.y  - q.z * q.x));
	e.data[2] = atan2f(2.0f * (q.w * q.z + q.x * q.y ), 1.0f - 2.0f * (q.y  * q.y  + q.z * q.z));
    return e;
}

struct quaternion_s Q_from_eulur(struct vector3f_s e)
{
    struct quaternion_s ret;
    double cosPhi_2 = cos((double)(e.data[0]) / 2.0);
	double sinPhi_2 = sin((double)(e.data[0]) / 2.0);
	double cosTheta_2 = cos((double)(e.data[1]) / 2.0);
	double sinTheta_2 = sin((double)(e.data[1]) / 2.0);
	double cosPsi_2 = cos((double)(e.data[2]) / 2.0);
	double sinPsi_2 = sin((double)(e.data[2]) / 2.0);

	ret.w = (float)(cosPhi_2 * cosTheta_2 * cosPsi_2 + sinPhi_2 * sinTheta_2 * sinPsi_2);
	ret.x = (float)(sinPhi_2 * cosTheta_2 * cosPsi_2 - cosPhi_2 * sinTheta_2 * sinPsi_2);
	ret.y = (float)(cosPhi_2 * sinTheta_2 * cosPsi_2 + sinPhi_2 * cosTheta_2 * sinPsi_2);
	ret.z = (float)(cosPhi_2 * cosTheta_2 * sinPsi_2 - sinPhi_2 * sinTheta_2 * cosPsi_2);
    return ret;
}


struct matrix3f_s   Q_to_matrix(struct quaternion_s q)
{
    struct matrix3f_s dst;

    float w = q.w;
    float x = q.x;
    float y = q.y;
    float z = q.z;

    dst.data[0][0] = 1.f - 2.f * y * y - 2.f * z * z;
    dst.data[0][1] = 2.f * (x * y + w * z);
    dst.data[0][2] = 2.f * (x * z - w * y);

    dst.data[1][0] = 2.f * (x * y - w * z);
    dst.data[1][1] = 1.f - 2.f * x * x - 2.f * z * z;
    dst.data[1][2] = 2.f * (y * z + w * x);

    dst.data[2][0] = 2.f * (x * z + w * y);
    dst.data[2][1] = 2.f * (y * z - w * x);
    dst.data[2][2] = 1.f - 2.f * x * x - 2.f * y * y;
}

struct quaternion_s Q_from_matrix(struct matrix3f_s r)
{
    struct quaternion_s dst;
    float q[4];

    float tr = r.data[0][0] + r.data[1][1] + r.data[2][2];
	if (tr > 0.0f) {
		float s = sqrtf(tr + 1.0f);
		q[0] = s * 0.5f;
		s = 0.5f / s;
		q[1] = (r.data[2][1] - r.data[1][2]) * s;
		q[2] = (r.data[0][2] - r.data[2][0]) * s;
		q[3] = (r.data[1][0] - r.data[0][1]) * s;
	} else {
		/* Find maximum diagonal element in dcm
		* store index in dcm_i */
		int dcm_i = 0,i = 0;
		for (i = 1; i < 3; i++) {
			if (r.data[i][i] > r.data[dcm_i][dcm_i]) {
				dcm_i = i;
			}
		}
		int dcm_j = (dcm_i + 1) % 3;
		int dcm_k = (dcm_i + 2) % 3;
		float s = sqrtf((r.data[dcm_i][dcm_i] - r.data[dcm_j][dcm_j] -
		r.data[dcm_k][dcm_k]) + 1.0f);
		q[dcm_i + 1] = s * 0.5f;
		s = 0.5f / s;
		q[dcm_j + 1] = (r.data[dcm_i][dcm_j] + r.data[dcm_j][dcm_i]) * s;
		q[dcm_k + 1] = (r.data[dcm_k][dcm_i] + r.data[dcm_i][dcm_k]) * s;
		q[0] = (r.data[dcm_k][dcm_j] - r.data[dcm_j][dcm_k]) * s;
	}

    dst.w = q[0];
    dst.x = q[1];
    dst.y = q[2];
    dst.z = q[3];
    
    return dst;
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
    qv.x = src.data[0];
    qv.y = src.data[1];
    qv.z = src.data[2];

    qi = Q_inverse(q);         // calc q.inverse
    qm = Q_multiply(qv,qi);  // qm = qv * q.inverse
    qm = Q_multiply(q,qm);   // qm = q * qm

    ret.data[0] = qm.x;
    ret.data[1] = qm.y;
    ret.data[2] = qm.z;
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
        if (cr.data[0] < cr.data[1]) {
            if (cr.data[0] < cr.data[2]) {
                cr = vector3f_init(1,0,0);
            } else {
                cr = vector3f_init(0,0,1);
            }
        } else {
            if (cr.data[1] < cr.data[2]) {
                cr = vector3f_init(0,1,0);
            } else {
                cr = vector3f_init(0,0,1);
            }
        }
        ret.w = 0;
        cr = vector3f_cross(src,cr);
    } else {
        // normal case, do half-way quaternion solution
        ret.w = dt + sqrt(vector3f_dot(src,src) * vector3f_dot(dst,dst));
    }
    
    ret.x = cr.data[0];
    ret.y = cr.data[1];
    ret.z = cr.data[2];

    return Q_normlize(ret);
}


struct quaternion_s Q_update_by_omega(struct quaternion_s src,struct vector3f_s w,float dt)
{
    struct quaternion_s dst;
    
    w = vector3f_scale(w,0.5f * dt);
    dst = src;
    
    dst.w += (-src.x * w.data[0] - src.y * w.data[1] - src.z * w.data[2]);
    dst.x += ( src.w * w.data[0] + src.y * w.data[2] - src.z * w.data[1]);
    dst.y += ( src.w * w.data[1] - src.x * w.data[2] + src.z * w.data[0]);
    dst.z += ( src.w * w.data[2] + src.x * w.data[1] - src.y * w.data[0]);
    
    return dst;
}
