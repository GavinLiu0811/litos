#include "mag.h"
#include <stdlib.h>
#include <string.h>
#include "device.h"
#include "hal_typedef.h"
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


void mag_thread(void *argv)
{
    int i;
    int _mag_fd;
    struct mag_report_s report;
    struct mag_data_s  mag_data;
    struct vector3f_s  mag_offset;
    enum Rotation mag_rotation;
    
    struct mag_device_s mag_list[] = {
        {"ist8310",ROTATION_ROLL_180_YAW_90},
        {"hmc5883",ROTATION_NONE},
    };
    
    struct param_update_s param_updated;
    
    orb_id_t    param_update_id;
    orb_topic_t mag_topic;
    
    for(i = 0; i < sizeof(mag_list) / sizeof(struct mag_device_s); i++){
        _mag_fd = lt_dev_open(mag_list[i].name,O_RDONLY);
        if(_mag_fd > -1){
            lsh_printf("mag device [%s] found\r\n",mag_list[i].name);
            mag_rotation = mag_list[i].rotation;
            break;
        }
    }
    
    if(_mag_fd < 0){
        lsh_printf("can't found any mag device\r\n");
    }
    
    
    param_set(MAG_OFFSET_X_NAME,0.f);
	param_set(MAG_OFFSET_Y_NAME,0.f);
	param_set(MAG_OFFSET_Z_NAME,0.f);
	param_set(MAG_RADIUS_NAME,350.f);
    
    mag_offset = vector3f_init(0,0,0);
    
    
    mag_topic = orb_advertise((char *)"mag",sizeof(struct mag_data_s));
    param_update_id = orb_subscribe("param_update");
    
    while(1){
        
        if(orb_copy(param_update_id,&param_updated,sizeof(param_updated),0) > 0){
            param_get(MAG_OFFSET_X_NAME,&mag_offset.data[0]);
            param_get(MAG_OFFSET_Y_NAME,&mag_offset.data[1]);
            param_get(MAG_OFFSET_Z_NAME,&mag_offset.data[2]);
            mag_offset = vector3f_scale(mag_offset,-1.f);
        }
        
        
        if(lt_dev_read(_mag_fd,&report,sizeof(report),0) > 0){
            mag_data.data = vector3f_from_array(report.data);
            rotate3(mag_data.data.data,mag_rotation);
            mag_data.caled = vector3f_add(mag_data.data,mag_offset);
            mag_data.temperature = report.temperature;
            mag_data.timestamp = 0;
            orb_publish(mag_topic,&mag_data,sizeof(mag_data));
        }
        
        lt_msleep(10);
    }
}

void mag_start(void)
{
    lt_thread_create(mag_thread,(char *)"mag",1024,NULL,20);
}

int mag_main(int argc,char *argv[])
{
    
    if(strcmp(argv[1],(char *)"start") == 0){
        lsh_printf("starting mag\r\n");
        mag_start();
    }
    
    lsh_printf("\r\nwrong arg\r\n");
    return 0;
}


    
    
