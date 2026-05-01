#ifndef PTTY_H
#define PTTY_H

#include "litos.h"
#include "device.h"
#include "ringbuffer.h"


#ifdef __cplusplus
extern "C" {
#endif


enum {
    PTTY_BUFFER_SIZE = 256,
    PTTY_IO_TIMEOUT = 128
};


struct ptty_device_s{
    struct lt_dev_s self;
    struct ptty_device_s *far;
    struct ring_buffer_s buf;
    char mem[PTTY_BUFFER_SIZE];
    mutex_t mutex;
    bool inited;
};


int ptty_register(struct ptty_device_s *former, char* former_name, struct ptty_device_s *latter, char* latter_name);

#ifdef __cplusplus
}
#endif

#endif