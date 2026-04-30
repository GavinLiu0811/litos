#include "mag.h"
#include <stdlib.h>
#include <string.h>
#include "device.h"
#include "device_types.h"
#include "litos.h"
#include "lsh.h"
#include "uorb.h"
#include "board.h"
#include "param.h"
#include "rotation.h"


struct mag_device_s{
    char *name;
    enum Rotation rotation;
};


static void mag_thread(void *argv)
{
    (void)argv;
    int i;
    int _mag_fd;
    struct mag_report_s report;
    struct mag_data_s  mag_data;
    struct vector3f_s  mag_offset;
    enum Rotation mag_rotation;
    
    struct mag_device_s mag_list[] = {
        {"/dev/ist8310",ROTATION_ROLL_180_YAW_90},
        {"/dev/hmc5883",ROTATION_PITCH_90},
        {"/dev/qmc5883",ROTATION_PITCH_90},
    };
    
    struct param_update_s param_updated;
    
    orb_id_t    param_update_id;
    orb_topic_t mag_topic;
    
    for(i = 0; i < sizeof(mag_list) / sizeof(struct mag_device_s); i++){  // cppcheck-suppress misra-c2012-10.4
        _mag_fd = vfs_open(mag_list[i].name,O_RDONLY);
        if(_mag_fd > -1){
            lsh_printf("mag device [%s] found\r\n",mag_list[i].name);
            mag_rotation = mag_list[i].rotation;
            break;
        }
    }
    
    if(_mag_fd < 0){
        lsh_printf("can't found any mag device\r\n");
    }
    
    
    char mag_ox_str[] = MAG_OFFSET_X_NAME;  // cppcheck-suppress misra-c2012-7.4
    (void)param_set(mag_ox_str,0.f);
	char mag_oy_str[] = MAG_OFFSET_Y_NAME;  // cppcheck-suppress misra-c2012-7.4
	(void)param_set(mag_oy_str,0.f);
	char mag_oz_str[] = MAG_OFFSET_Z_NAME;  // cppcheck-suppress misra-c2012-7.4
	(void)param_set(mag_oz_str,0.f);
	char mag_rad_str[] = MAG_RADIUS_NAME;  // cppcheck-suppress misra-c2012-7.4
	(void)param_set(mag_rad_str,350.f);
    
    mag_offset = vector3f_init(0.0f,0.0f,0.0f);
    
    
    mag_topic = orb_advertise((char *)"mag",sizeof(struct mag_data_s));  // cppcheck-suppress misra-c2012-11.8
    char pu_str[] = "param_update";  // cppcheck-suppress misra-c2012-7.4
    param_update_id = orb_subscribe(pu_str);
    
    while(1){
        if(orb_copy(param_update_id,&param_updated,sizeof(param_updated),0) > 0){
            char p_get_ox_str[] = MAG_OFFSET_X_NAME;  // cppcheck-suppress misra-c2012-7.4
            (void)param_get(p_get_ox_str,&mag_offset.data[0]);
            char p_get_oy_str[] = MAG_OFFSET_Y_NAME;  // cppcheck-suppress misra-c2012-7.4
            (void)param_get(p_get_oy_str,&mag_offset.data[1]);
            char p_get_oz_str[] = MAG_OFFSET_Z_NAME;  // cppcheck-suppress misra-c2012-7.4
            (void)param_get(p_get_oz_str,&mag_offset.data[2]);
        }
        
        if(vfs_read(_mag_fd,&report,sizeof(report)) > 0){
            mag_data.raw = vector3f_from_array(report.data);
            rotate3(mag_data.raw.data,mag_rotation);
            mag_data.caled = vector3f_minus(mag_data.raw,mag_offset);
            mag_data.temperature = report.temperature;
            mag_data.timestamp = 0;
            (void)orb_publish(mag_topic,&mag_data,sizeof(mag_data));
        }
        
        lt_msleep(10);
    }
}

void mag_start(void)
{
    (void)lt_thread_create(mag_thread,(char *)"mag",384,NULL,20);  // cppcheck-suppress misra-c2012-11.8
}

// cppcheck-suppress misra-c2012-8.4
int mag_main(int argc,char *argv[])
{
    (void)argc;
    
    if(strcmp(argv[1],(char *)"start") == 0){  // cppcheck-suppress misra-c2012-11.8
        lsh_printf("starting mag\r\n");
        mag_start();
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}


    
    
