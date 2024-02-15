#ifndef _PILINK_STREAM_H_
#define _PILINK_STREAM_H_

#include <stdint.h>
#include "uorb.h"
#include "pilink_core.h"
#include "pilink_pilot.h"
#include "board.h"

#define PILINK_STREAMS_MAX   64

#define SYSTEM_ID    1
#define COMPONENT_ID 1

struct pilink_stream_s{
    char     *name;
    void     (*send)(int dev, struct pilink_stream_s *stream);
    uint64_t interval_ms;
    uint64_t timestamp_last;
};

struct pilink_heartbeat_stream_s
{
    struct pilink_stream_s stream;
};

struct pilink_imu_stream_s
{
    struct pilink_stream_s stream;
    orb_id_t imu_id;
};

struct pilink_attitude_stream_s
{
    struct pilink_stream_s stream;
    orb_id_t att_id;
};

struct pilink_manual_stream_s
{
    struct pilink_stream_s stream;
    orb_id_t manual_id;
};

struct pilink_setpoint_stream_s
{
    struct pilink_stream_s stream;
    orb_id_t setpoint_id;
};

struct pilink_local_pos_stream_s
{
    struct pilink_stream_s stream;
    orb_id_t local_pos_id;
};

struct pilink_pos_est_info_stream_s
{
    struct pilink_stream_s stream;
    orb_id_t est_info_id;
};

struct pilink_baro_stream_s
{
    struct pilink_stream_s stream;
    orb_id_t baro_id;
};

struct pilink_mag_stream_s
{
    struct pilink_stream_s stream;
    orb_id_t mag_id;
};

struct pilink_actuator_stream_s
{
    struct pilink_stream_s stream;
    orb_id_t actuator_id;
};

extern struct pilink_stream_s *global_pilink_streams[];

#endif
