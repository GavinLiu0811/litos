#ifndef _MAVLINK_STREAM_H_
#define _MAVLINK_STREAM_H_

#include <stdint.h>
#include "uorb.h"
#include "mavlink2/common/mavlink.h"

#define MAVLINK_STREAMS_MAX   64

#define SYSTEM_ID    1
#define COMPONENT_ID 1


struct mavlink_channel_s{
    char *port;
    int   fd;
    int   chan;
};

struct mavlink_stream_s{
    char     *name;
    void     (*send)(struct mavlink_channel_s *channel,struct mavlink_stream_s *stream);
    uint64_t interval_ms;
    uint64_t timestamp_last;
};

struct mavlink_heartbeat_stream_s
{
    struct mavlink_stream_s stream;
};

struct mavlink_ping_stream_s
{
    struct mavlink_stream_s stream;
    uint32_t sequence;
};

struct mavlink_highres_imu_stream_s
{
    struct mavlink_stream_s stream;
    orb_id_t imu_id;
    orb_id_t mag_id;
};

struct mavlink_attitude_stream_s
{
    struct mavlink_stream_s stream;
    orb_id_t att_id;
};

struct mavlink_manual_stream_s
{
    struct mavlink_stream_s stream;
    orb_id_t manual_id;
};

struct mavlink_setpoint_stream_s
{
    struct mavlink_stream_s stream;
    orb_id_t setpoint_id;
};

struct mavlink_local_pos_stream_s
{
    struct mavlink_stream_s stream;
    orb_id_t local_pos_id;
};

struct mavlink_altitude_stream_s
{
    struct mavlink_stream_s stream;
    orb_id_t baro_id;
};


int mavlink_stream_send_msg(int fd,mavlink_message_t *msg);

extern struct mavlink_stream_s *global_mavlink_streams[];

#endif
