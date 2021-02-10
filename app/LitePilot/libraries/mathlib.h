#ifndef _MATHLIB_H_
#define _MATHLIB_H_

#include <stdbool.h>
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <float.h>

#ifndef M_PI
#define M_PI		(3.14159265358979323846)
#endif

#ifndef M_PI_2
#define M_PI_2		(2.0 * 3.14159265358979323846)
#endif

#ifndef M_PI_F
#define M_PI_F		(float)(M_PI)
#endif




static inline float complementary_filter(float input1,float input2,float filter)
{
	return ((input1 * filter) + (input2 * (1.0f - filter)));
}

static inline float radians(float deg)
{
	return deg * (M_PI_F / 180.f);
}

static inline float degrees(float rad)
{
	return rad * (180.0f / M_PI_F);
}

static inline float invSqrt(float x)
{
	float halfx = 0.5f * x;
	float y = x;
	long i = *(long*)&y;
	i = 0x5f3759df - (i>>1);
	y = *(float*)&i;
	y = y * (1.5f - (halfx * y * y));
	return y;
}

static inline int min(int val1, int val2)
{
	return (val1 < val2) ? val1 : val2;
}

static inline int max(int val1, int val2)
{
	return (val1 > val2) ? val1 : val2;
}

static inline float sq(float v) 
{
	return v*v;
}

static inline float length2f(float a, float b)
{
	return sqrtf(sq(a)+sq(b));
}

static inline float length3f(float a, float b, float c) 
{
	return sqrtf(sq(a)+sq(b)+sq(c));
}


static inline float included_angle(float x1,float y1,float x2,float y2)
{
	float len1 = length2f(x1,y1);
	float len2 = length2f(x2,y2);
	float inner_product = x1*x2+y1*y2;

	return acosf(inner_product / (len1 * len2));
}

static inline float constrain_float(float amt, float low, float high)
{
	if (isnan(amt)) {
		return (low+high)*0.5f;
	}
	return ((amt)<(low)?(low):((amt)>(high)?(high):(amt)));
}

static inline int8_t constrain_int8(int8_t amt, int8_t low, int8_t high) 
{
	return ((amt)<(low)?(low):((amt)>(high)?(high):(amt)));
}

static inline int16_t constrain_int16(int16_t amt, int16_t low, int16_t high) 
{
	return ((amt)<(low)?(low):((amt)>(high)?(high):(amt)));
}

static inline uint16_t constrain_uint16(uint16_t amt, uint16_t low, uint16_t high) 
{
	return ((amt)<(low)?(low):((amt)>(high)?(high):(amt)));
}

static inline int32_t constrain_int32(int32_t amt, int32_t low, int32_t high)
{
	return ((amt)<(low)?(low):((amt)>(high)?(high):(amt)));
}


static inline float wrap_pi(float angle)
{
	if(angle > M_PI_F){
		angle = fmod(angle,M_PI_F) - M_PI_F;
	}else if(angle < -M_PI_F){
		angle = fmod(angle,M_PI_F) + M_PI_F;
	}
    return angle;
}


#endif

