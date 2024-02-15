#ifndef _BARO_H_
#define _BARO_H_

#include <stdint.h>

struct baro_data_s{
    float alt;
    float alt_last;
    float vel;
    float pressure;
    float temperature;
    uint64_t timestamp;
};

void baro_start(void);
int baro_main(int argc,char *argv[]);

#endif
