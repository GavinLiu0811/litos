#include "param_manager.h"
#include "litos.h"
#include "uorb.h"
#include "param.h"
#include "lsh.h"
#include "string.h"
#include "stdlib.h"

static orb_topic_t param_topic;
static struct param_update_s  param_update_data;
static struct param_manager_s param_maneger;
static mutex_t param_lock;
static int param_flash_dev;

void param_init(void)  // cppcheck-suppress misra-c2012-8.7
{
    param_lock = lt_mutex_create();
    (void)param_manager_init(&param_maneger);
    
    /* cppcheck-suppress [misra-c2012-7.4] */
    /* cppcheck-suppress [misra-c2012-11.8] */
    param_topic = orb_advertise("param_update",sizeof(struct param_update_s));
    param_update_data.updated_time = 0;
    
    param_flash_dev = vfs_open("/dev/flash",O_RDWR);
    if(param_flash_dev < 0){
        lsh_printf("[PARAM]Can't open flash device\r\n");
    }
}

int param_set(char *name,float val)
{
    int ret = -1;
    if(lt_mutex_take(param_lock,10000) == LT_OK){   
        ret = param_manager_set(&param_maneger,name,val);
        (void)lt_mutex_release(param_lock);
        param_notify_change();
    }
    return ret;
}

int  param_get(char *name,float *val)
{
    int ret = -1;
    if(lt_mutex_take(param_lock,10000) == LT_OK){   
        ret = param_manager_get(&param_maneger,name,val);
        (void)lt_mutex_release(param_lock);
    }
    return ret;
}

int param_save(void)
{
    if(lt_mutex_take(param_lock,10000) == LT_OK){   
        // cppcheck-suppress misra-c2012-10.4
        (void)vfs_write(param_flash_dev,&param_maneger.param_list,(int)(sizeof(param_maneger.param_list) / 4));
        (void)lt_mutex_release(param_lock);
    }
    
    return 0;
}

int param_load(void)
{
    int ret = -1;
    struct param_info_s count_info;
    
    if(lt_mutex_take(param_lock,10000) == LT_OK){   
        // cppcheck-suppress misra-c2012-10.4
        (void)vfs_read(param_flash_dev,&count_info,(int)(sizeof(struct param_info_s) / 4));
        
        if(strncmp(count_info.name,"param_count",11) == 0){
            // cppcheck-suppress misra-c2012-10.4
            (void)vfs_read(param_flash_dev,&param_maneger.param_list,(int)(sizeof(param_maneger.param_list) / 4));
            param_notify_change();
            ret = 0;
        }
        (void)lt_mutex_release(param_lock);
    }
    
    return ret;
}

void param_notify_change(void)
{
    param_update_data.updated_time++;
    (void)orb_publish(param_topic,&param_update_data,sizeof(param_update_data));
}


static void param_cmd_list(void)
{
    if(lt_mutex_take(param_lock,5000) == LT_OK){ 
        for(int i = 0;(i < PARAM_COUNT_MAX);i++){
            if((unsigned char)param_maneger.param_list[i].name[0] != (unsigned char)0x00){
                lsh_printf("%s = %f\r\n",param_maneger.param_list[i].name,param_maneger.param_list[i].val);
                (void)lt_msleep(10);
            }
        }
        (void)lt_mutex_release(param_lock);
    }
}

int param_main(int argc, char *argv[])  // cppcheck-suppress misra-c2012-8.7
{
    (void)argc;
    float val;
    
    if(argc == 2){
        if(strncmp(argv[1],"list",4) == 0){
            param_cmd_list();       
        }
        
        if(strncmp(argv[1],"save",4) == 0){
            (void)param_save();
        }
        
        if(strncmp(argv[1],"load",4) == 0){
            (void)param_load();
        }
    }
    
    if(argc == 4){
        if(strncmp(argv[1],"set",3) == 0){ 
            if(param_set(argv[2],atof(argv[3])) < 0){     
                lsh_printf("Set %s failed\r\n",argv[2]);
            }else{
                (void)param_get(argv[2],&val);
                lsh_printf("%s is set to %f\r\n",argv[2],val);
            }
        }
    }
       
    
    return 0;
}
