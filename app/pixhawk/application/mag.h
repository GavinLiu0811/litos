#ifndef _MAG_H_
#define _MAG_H_

#include <stdint.h>

struct mag_data_s{
    float data[3];
    float temperature;
    uint64_t timestamp;
};



#endif
