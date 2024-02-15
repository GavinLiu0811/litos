#include "param_manager.h"
#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include "litos.h"

void param_manager_init(struct param_manager_s *manager)
{
    char param_count_name[] = "param_count";
    
    memset(manager,0x00,sizeof(struct param_manager_s));
    
    memcpy(manager->param_list[0].name,param_count_name,sizeof(param_count_name));
    manager->param_list[0].val = 0.f;
}

int param_manager_add(struct param_manager_s *manager,char *name,float val)
{
    int i;
    int param_unused = -1;
    int name_len;
    
    name_len = strlen(name);
    if(name_len > PARAM_NAME_LENGTH_MAX){
        return -1;
    }

    for(i = 0;i < PARAM_COUNT_MAX;i++){
        if(manager->param_list[i].name[0] == 0x00){
            param_unused = i;
        }
    }
    
    if(param_unused > 0){
        memset(manager->param_list[param_unused].name,0x00,PARAM_NAME_LENGTH_MAX);
        memcpy(manager->param_list[param_unused].name,name,name_len);
        manager->param_list[param_unused].val = val;
        manager->param_list[0].val += 1.f;
        return 0;
    }else{
        return -2;
    } 
}

struct param_info_s * param_manager_find(struct param_manager_s *manager,char *name)
{ 
    int i;
    int name_len;
    
    name_len = strlen(name);
    if(name_len > PARAM_NAME_LENGTH_MAX){
        return NULL;
    }
    
    for(i = 0;i < PARAM_COUNT_MAX;i++){
        if(strlen(manager->param_list[i].name) == name_len){
            if(strncmp(manager->param_list[i].name,name,name_len) == 0){
                return &manager->param_list[i];
            }
        }
    }
    
    return NULL;
}

void param_manager_delete_all(struct param_manager_s *manager)
{ 
    int i;
    
    for(i = 1;i < PARAM_COUNT_MAX;i++){
        manager->param_list[i].name[0] = 0x00;
    }
    manager->param_list[0].val = 0.f;
}

int param_manager_set(struct param_manager_s *manager,char *name,float val)
{
    struct param_info_s *param;

    param = param_manager_find(manager,name);

    if(param == NULL){
        return param_manager_add(manager,name,val);
    }else{
        param->val = val;
        return 0;
    }
}

int param_manager_get(struct param_manager_s *manager,char *name,float *val)
{
    struct param_info_s *param;

    param = param_manager_find(manager,name);

    if(param == NULL){
        return -1;
    }else{
        *val = param->val;
        return 0;
    }
}

int  param_manager_count(struct param_manager_s *manager)
{     
    return (int)manager->param_list[0].val;
}


