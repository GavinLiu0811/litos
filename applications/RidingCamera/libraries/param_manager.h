#ifndef _PARAM_MANAGER_H_
#define _PARAM_MANAGER_H_

#define PARAM_NAME_LENGTH_MAX  28
#define PARAM_COUNT_MAX        100

struct param_info_s{ 
    char  name[PARAM_NAME_LENGTH_MAX];
    float val; 
};

struct param_manager_s{
    struct param_info_s param_list[PARAM_COUNT_MAX];
};

void param_manager_init(struct param_manager_s *manager);

/* the maximum length of name is indicated by PARAM_NAME_LENGTH_MAX, now it's 28 */
int  param_manager_add(struct param_manager_s *manager,char *name,float val);
int  param_manager_count(struct param_manager_s *manager);
void param_manager_delete_all(struct param_manager_s *manager);
int  param_manager_set(struct param_manager_s *manager,char *name,float val);
int  param_manager_get(struct param_manager_s *manager,char *name,float *val);
int  param_parse_line(struct param_info_s *param,char *line);

struct param_info_s * param_manager_find(struct param_manager_s *manager,char *name);


#endif
