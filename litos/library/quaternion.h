#ifndef _QUATERNION_H_
#define _QUATERNION_H_


typedef struct{
	float data[4];
}Quaternion;

typedef struct{
	float data[3];
}EularAngle;

typedef struct{
	float data[3][3];
}DCMatrix;

#endif
