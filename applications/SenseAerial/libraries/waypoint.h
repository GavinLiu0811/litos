#ifndef __WAYPOINT_H__
#define __WAYPOINT_H__

#include "vector.h"

#define ROUTE_MAX_WAPOINTS    10


struct waypoint_s {
    struct vector3f_s target;
    float  waiting_time;
    float  radius;
    void   *task();
};

struct route_s {
    struct waypoint_s waypoints[ROUTE_MAX_WAPOINTS];
    int waypoints_num;
    int current_waypoint;
};

void route_init(struct route_s *route);
int  route_add_waypoint(struct route_s *route,struct waypoint_s waypoint);
struct waypoint_s route_get_current_waypoint(struct route_s *route);
void route_move(struct route_s *route);
void route_reset(struct route_s *route);


#endif

