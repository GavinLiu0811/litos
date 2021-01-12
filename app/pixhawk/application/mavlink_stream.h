#ifndef _MAVLINK_STREAM_H_
#define _MAVLINK_STREAM_H_

#include <stdint.h>
#include "uorb.h"


struct mavlink_stream_s{
    char     *name;
    void     (*stream_tx)(int id);
    uint64_t interval_ms;
    uint64_t timestamp_last;
    orb_id_t orb_id[3];
};

struct mavlink_channel_s{
    char *port;
    int   fd;

}

#endif