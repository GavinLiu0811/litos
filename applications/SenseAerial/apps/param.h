#ifndef PARAM_H_
#define PARAM_H_

#include <stdint.h>


struct param_update_s{
    uint32_t param_num;
    uint32_t updated_time;
};

void param_init(void);

/* the maximum length of name is indicated by PARAM_NAME_LENGTH_MAX, now it's 28 */
int  param_set(char *name,float val);
int  param_get(char *name,float *val);
int  param_save(void);
int  param_load(void);
void param_notify_change(void);
int  param_main(int argc, char *argv[]);

#endif
