#ifndef _MAG_H_
#define _MAG_H_

#include <stdint.h>
#include "vector.h"

struct mag_data_s{
    struct vector3f_s data;
    float temperature;
    uint64_t timestamp;
};



#endif
