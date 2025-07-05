#ifndef _DEV_DATA_IO_H_
#define _DEV_DATA_IO_H_

#ifdef __cplusplus
extern "C" {
#endif


struct temperature_report_s{
	float temperature;   /* unit: degree  */
};

struct brightness_report_s{
	float b[4];      /* unit: lm, order is RGBW  */ 
};

struct baro_report_s{
	float pressure;      /* unit: mbar  */ 
	float temperature;   /* unit: degree  */
};

struct acc_report_s{
	float data[3];       /* unit: m/s^2  */ 
	float temperature;    /* unit: degree  */
};

struct gyro_report_s{
	float data[3];        /* unit: rad/s  */ 
	float temperature;    /* unit: degree  */
};

struct mag_report_s{
	float data[3];        /* unit: mguess  */ 
	float temperature;   /* unit: degree  */
};

struct imu_report_s{
	struct acc_report_s  acc;
	struct gyro_report_s gyro;
};

struct imu_fifo_report_s{
    unsigned char samples;
    struct imu_report_s reports[32];
};

struct mmWave_radar_report_s{
    float vel;
};


struct encoder_report_s{
    int position[8];
    int valid_channels;
};

#define PWM_CHANNEL_MAX    16

struct pwm_data_s{
    float frequency;
    float duty_cycle[PWM_CHANNEL_MAX];
    unsigned char valid_channels;
};

struct lcd_string_s{
    int x;
    int y;
    char *str;
};

struct rgb_color_s{
    unsigned char red;
    unsigned char green;
    unsigned char blue;
};

enum gpio_mode_e{
    GPIO_MODE_INPUT = 1,
    GPIO_MODE_OUTPUT,
};

#define LT_GPIO_MODE_INPUT     0
#define LT_GPIO_MODE_OUTPUT    1
#define LT_GPIO_MODE_AF        2
#define LT_GPIO_MODE_ANALOG    3

#define LT_GPIO_PULL_NONE      0
#define LT_GPIO_PULLUP         1
#define LT_GPIO_PULLDOWN       2

#define LT_GPIO_OTYPE_PP       0
#define LT_GPIO_OTYPE_OD       1

#define LT_GPIO_SPEED_LOW        0
#define LT_GPIO_SPEED_MEDIUM     1
#define LT_GPIO_SPEED_HIGH       2
#define LT_GPIO_SPEED_VERYHIGH   3

enum GPIO_port_e{
    GPIO_PORT_A = 0x2000,
    GPIO_PORT_B = 0x2001,
    GPIO_PORT_C = 0x2002,
    GPIO_PORT_D = 0x2003,
    GPIO_PORT_E = 0x2004,
    GPIO_PORT_F = 0x2005,
    GPIO_PORT_G = 0x2006,
    GPIO_PORT_H = 0x2007,
};

struct gpio_info_s {
    unsigned char  port;     // 0 = A, 1 = B, 2 = C ... 最多到K
    unsigned char  pin;      // 0 ~ 15
    unsigned char  mode;     // GPIO_MODE_*
    unsigned char  pull;     // GPIO_PULL_*
    unsigned char  otype;    // GPIO_OTYPE_*
    unsigned char  speed;    // GPIO_SPEED_*
    unsigned char  alternate; // AF[0~15]，仅当 mode == AF 时生效
    unsigned char  status;   // 当前输出状态，0 = 低，1 = 高，用于 write/ioctl
};

enum ioctl_cmd_s{
    IO_CMD_USR1 = 0x1000,
    IO_CMD_USR2,
    IO_CMD_USR3,
    IO_CMD_SET_RANGE1,
    IO_CMD_SET_RANGE2,
    IO_CMD_SET_RANGE3,
};




#ifdef __cplusplus
}
#endif

#endif
