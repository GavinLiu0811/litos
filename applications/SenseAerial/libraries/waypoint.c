#include "waypoint.h"

void waypoint_set_param(struct waypoint_s *wp, float waiting_time, float radius)
{
    wp->waiting_time = waiting_time;
    wp->radius = radius;
}

void waypoint_set_target(struct waypoint_s *wp, float x, float y,float z)
{
    wp->target = vector3f_init(x,y,z);
}

void route_init(struct route_s *route)
{
    route->waypoints_num = 0;
    route->current_waypoint = 0;
}

int route_add_waypoint(struct route_s *route,struct waypoint_s waypoint)
{
    if(route->waypoints_num < ROUTE_MAX_WAPOINTS - 1){
        route->waypoints[route->waypoints_num++] = waypoint;
        return 0;
    }else{
        return -1;
    }
}

struct waypoint_s route_get_current_waypoint(struct route_s *route)
{
    if(route->current_waypoint >= route->waypoints_num){
        route->current_waypoint = route->waypoints_num - 1;
    }

    return route->waypoints[route->current_waypoint];
}

void route_move(struct route_s *route)
{
    if(route->waypoints_num < 1){
        return ;
    }

    if(route->current_waypoint < route->waypoints_num - 1){
        route->current_waypoint++;
    }
}

void route_reset(struct route_s *route)
{
    route->current_waypoint = 0;
}