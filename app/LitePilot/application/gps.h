#ifndef _GPS_H_
#define _GPS_H_

#include "ubx.h"

void gps_thread(void *argv);
void gps_start(void);
int  gps_main(int argc,char *argv[]);

#endif
