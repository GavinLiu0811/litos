#ifndef _APP_GALINK_H_

#include "pilink_core.h"

void pilink_thread(void *argv);
void pilink_start(void);
int  pilink_main(int argc,char *argv[]);

int  pilink_put_message(char *msg, int len);

#endif