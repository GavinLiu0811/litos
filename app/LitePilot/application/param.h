#ifndef _PARAM_H_
#define _PARAM_H_

void param_init(void);
void param_set(char *name,float val);
int  param_get(char *name,float *val);
int  param_save(void);
int  param_load(void);

#endif