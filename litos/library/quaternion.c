#include "quaternion.h"

void qua_add(Quaternion *a,Quaternion *b,Quaternion *s)
{
	s->data[0] = a->data[0] + b->data[0];
	s->data[1] = a->data[1] + b->data[1];
	s->data[2] = a->data[2] + b->data[2];
	s->data[3] = a->data[3] + b->data[3];
}
