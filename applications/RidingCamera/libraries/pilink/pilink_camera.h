#ifndef _PILINK_CAMERA_H_
#define _PILINK_CAMERA_H_

#define PILINK_TYPE_CAM_CMD               0x0101
#define PILINK_TYPE_CAM_SENSOR_INFO       0x0201
#define PILINK_TYPE_CAM_PARAM             0x0301
#define PILINK_TYPE_CAM_ACK               0xF101

#pragma pack(1)

enum pilink_camera_cmd_e{
    PILINK_CAMERA_COMMAND_TAKE      = 0x0201,
    PILINK_CAMERA_COMMAND_FOCUS     = 0x0204,
    PILINK_CAMERA_COMMAND_FLASH     = 0x0208,
    
    PILINK_CAMERA_COMMAND_SET_PARAM = 0x0210,
    PILINK_CAMERA_COMMAND_GET_PARAM = 0x0220,
    PILINK_CAMERA_COMMAND_ACK_PARAM = 0x0240,
  
    PILINK_CAMERA_COMMAND_SWITCH    = 0x0301,
    PILINK_CAMERA_COMMAND_ENABLE_SHUTTER    = 0x0302,
    PILINK_CAMERA_COMMAND_DISABLE_SHUTTER   = 0x0304,
};

enum pilink_camera_param_e{
    PILINK_CAMERA_PARAM_TIMING_SHUTTER_ON   = 0x0101,
    PILINK_CAMERA_PARAM_TIMING_SHUTTER_OFF  = 0x0102,
    PILINK_CAMERA_PARAM_TIMING_FLASH_ON     = 0x0103,
    PILINK_CAMERA_PARAM_TIMING_FLASH_OFF    = 0x0104,
    PILINK_CAMERA_PARAM_TIMING_TX_CAM_ON    = 0x0105,
    PILINK_CAMERA_PARAM_TIMING_FOCUS_ON     = 0x0106,
    PILINK_CAMERA_PARAM_TIMING_FOCUS_OFF    = 0x0107,
    PILINK_CAMERA_PARAM_TIMING_SHUTTER2_ON  = 0x0108,
    PILINK_CAMERA_PARAM_TIMING_SHUTTER2_OFF = 0x0109,
};

struct pilink_camera_cmd_s{
    unsigned long long timestamp;
    unsigned int       command;
    unsigned int       param[3];
};


struct pilink_camera_sensor_info_s{
    unsigned long long timestamp;
    unsigned int       type;
    unsigned int       value[4];
};

enum pilink_camera_sensor_type_e{ 
    PILINK_CAMERA_SENSOR_TYPE_TRIGGER     = 0x0201,
    PILINK_CAMERA_SENSOT_TYPE_TEMPERATURE = 0x0202,
    PILINK_CAMERA_SENSOT_TYPE_BRIGHT      = 0x0204,
};

struct pilink_camera_params_s{
    unsigned long long timestamp;
    unsigned short     param[12];
};

struct pilink_camera_ack_s{
    unsigned long long timestamp;
    unsigned int       type;
    unsigned int       param;
};


#pragma pack()


#endif
