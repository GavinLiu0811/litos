/**
 * @file          device_types.h
 * @author        Gavin Liu
 * @version       v0.1
 * @brief         Data type definitions for litos device drivers.
 *                Contains sensor report structures, GPIO configuration,
 *                PWM data, LCD string, and other driver-specific data types
 *                used for data exchange between drivers and applications.
 *
 * Change Logs:
 * Date           Author       Notes
 * 2016-05-22     Gavin Liu    release
 */

#ifndef DEV_DATA_IO_H_
#define DEV_DATA_IO_H_

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Temperature sensor report data */
struct temperature_report_s{
	float temperature;   /**< temperature value, unit: degree Celsius */
};

/** @brief Brightness (light sensor) report data */
struct brightness_report_s{
	float b[4];      /**< brightness per channel, unit: lm, order is RGBW */
};

/** @brief Barometric pressure sensor report data */
struct baro_report_s{
	float pressure;      /**< pressure value, unit: mbar */
	float temperature;   /**< temperature value, unit: degree Celsius */
};

/** @brief Accelerometer sensor report data */
struct acc_report_s{
	float data[3];       /**< acceleration on X/Y/Z axes, unit: m/s^2 */
	float temperature;   /**< temperature value, unit: degree Celsius */
};

/** @brief Gyroscope sensor report data */
struct gyro_report_s{
	float data[3];       /**< angular rate on X/Y/Z axes, unit: rad/s */
	float temperature;   /**< temperature value, unit: degree Celsius */
};

/** @brief Magnetometer sensor report data */
struct mag_report_s{
	float data[3];       /**< magnetic field on X/Y/Z axes, unit: mgauss */
	float temperature;   /**< temperature value, unit: degree Celsius */
};

/** @brief Combined IMU (accelerometer + gyroscope) report data */
struct imu_report_s{
	struct acc_report_s  acc;   /**< accelerometer data */
	struct gyro_report_s gyro;  /**< gyroscope data */
};

/** @brief IMU FIFO batch report (multiple samples at once) */
struct imu_fifo_report_s{
    unsigned char samples;                      /**< number of valid samples in the FIFO */
    struct imu_report_s reports[32];            /**< array of IMU samples */
};

/** @brief mmWave radar sensor report data */
struct mmWave_radar_report_s{
    float vel;   /**< velocity detected by radar */
};

/** @brief Encoder report data (up to 8 channels) */
struct encoder_report_s{
    int position[8];        /**< encoder position for each channel */
    int valid_channels;     /**< number of valid encoder channels */
};

/** @brief Maximum number of PWM channels */
enum { PWM_CHANNEL_MAX = 16 };

/** @brief PWM output data configuration */
struct pwm_data_s{
    float frequency;                                /**< PWM frequency in Hz */
    float duty_cycle[PWM_CHANNEL_MAX];              /**< duty cycle per channel (0.0 ~ 1.0) */
    unsigned char valid_channels;                   /**< number of valid PWM channels */
};

/** @brief LCD string display parameters */
struct lcd_string_s{
    int x;          /**< X position (pixels) */
    int y;          /**< Y position (pixels) */
    char *str;      /**< pointer to the string to display */
};

/** @brief RGB color value */
struct rgb_color_s{
    unsigned char red;     /**< red component (0-255) */
    unsigned char green;   /**< green component (0-255) */
    unsigned char blue;    /**< blue component (0-255) */
};

/** @brief GPIO mode configuration */
enum { LT_GPIO_MODE_INPUT = 0, LT_GPIO_MODE_OUTPUT = 1, LT_GPIO_MODE_AF = 2, LT_GPIO_MODE_ANALOG = 3 };

/** @brief GPIO pull resistor configuration */
enum { LT_GPIO_PULL_NONE = 0, LT_GPIO_PULLUP = 1, LT_GPIO_PULLDOWN = 2 };

/** @brief GPIO output type */
enum { LT_GPIO_OTYPE_PP = 0, LT_GPIO_OTYPE_OD = 1 };

/** @brief GPIO output speed */
enum { LT_GPIO_SPEED_LOW = 0, LT_GPIO_SPEED_MEDIUM = 1, LT_GPIO_SPEED_HIGH = 2, LT_GPIO_SPEED_VERYHIGH = 3 };

/** @brief GPIO port enumeration */
enum GPIO_port_e{
    GPIO_PORT_A = 0x2000,   /**< GPIO port A */
    GPIO_PORT_B = 0x2001,   /**< GPIO port B */
    GPIO_PORT_C = 0x2002,   /**< GPIO port C */
    GPIO_PORT_D = 0x2003,   /**< GPIO port D */
    GPIO_PORT_E = 0x2004,   /**< GPIO port E */
    GPIO_PORT_F = 0x2005,   /**< GPIO port F */
    GPIO_PORT_G = 0x2006,   /**< GPIO port G */
    GPIO_PORT_H = 0x2007,   /**< GPIO port H */
};

/**
 * @brief GPIO pin configuration structure
 *
 * Complete description of a GPIO pin including port, pin number,
 * mode, pull resistor, output type, speed, and alternate function.
 */
struct gpio_info_s {
    unsigned char  port;     /**< GPIO port: 0 = A, 1 = B, 2 = C ... up to K */
    unsigned char  pin;      /**< GPIO pin number: 0 ~ 15 */
    unsigned char  mode;     /**< pin mode: LT_GPIO_MODE_INPUT/OUTPUT/AF/ANALOG */
    unsigned char  pull;     /**< pull resistor: LT_GPIO_PULL_NONE/PULLUP/PULLDOWN */
    unsigned char  otype;    /**< output type: LT_GPIO_OTYPE_PP (push-pull) or OD (open-drain) */
    unsigned char  speed;    /**< output speed: LT_GPIO_SPEED_LOW/MEDIUM/HIGH/VERYHIGH */
    unsigned char  alternate; /**< alternate function AF[0~15], only valid when mode == AF */
    unsigned char  status;   /**< current output level: 0 = low, 1 = high, used for write/ioctl */
};

/** @brief Custom IOCTL command codes for drivers */
enum ioctl_cmd_s{
    IO_CMD_USR1 = 0x1000,       /**< user-defined command 1 */
    IO_CMD_USR2,                /**< user-defined command 2 */
    IO_CMD_USR3,                /**< user-defined command 3 */
    IO_CMD_SET_RANGE1,          /**< set range 1 */
    IO_CMD_SET_RANGE2,          /**< set range 2 */
    IO_CMD_SET_RANGE3,          /**< set range 3 */
};

#ifdef __cplusplus
}
#endif

#endif
