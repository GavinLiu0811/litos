#ifndef _SPHERE_FIT_H_
#define _SPHERE_FIT_H_

#include "vector.h"

int sphere_fit_least_squares(const struct vector3f_s *samples,unsigned int size, unsigned int max_iterations, float delta,
                        struct vector3f_s *origin, float *sphere_radius);

#endif

