/**
 * @file    board.h
 * @brief   STM32H743-Nucleo 板级配置头文件 (STM32H743VGT6)
 * @author  litos 团队
 * @date    2024
 *
 * @par ChangeLog:
 * - 初始版本：定义 Nucleo-H743ZI 开发板的外设映射及控制参数默认值
 *
 * @note STM32H743 Nucleo 开发板的硬件配置定义。
 *       使用 libopencm3 库进行底层驱动。
 */

#ifndef _BOARD_H_
#define _BOARD_H_

/*========================== 板级标识 ==========================*/

/** @brief 板级 ID：0x01 （Nucleo-H743ZI） */
#define BOARD_ID   0x01

/*========================== 外设设备映射 ==========================*/

/** @brief 控制台 Shell 设备：ttyS1 (USART1) */
#define SHELL_DEVICE     "ttyS1"
/** @brief MAVLink 设备：ttyS2 (USART2) */
#define MAVLINK_DEVICE   "ttyS2"
/** @brief GPS 设备：ttyS3 (USART3) */
#define GPS_DEVICE       "ttyS3"

/*========================== IMU 安装旋转 ==========================*/

#define IMU1_ROTATION           ROTATION_NONE
#define IMU2_ROTATION           ROTATION_NONE
#define IMU3_ROTATION           ROTATION_NONE
#define IMU4_ROTATION           ROTATION_NONE

/*========================== 控制参数默认值 ==========================*/

#define MANUAL_ATT_MAX          (45.f / 57.29f)

/* 姿态控制参数 */
#define ATT_ROLL_P_VAL          6.5f
#define PITCH_ROLL_P_VAL        6.5f
#define YAW_ROLL_P_VAL          3.5f

/* 角速度控制参数 */
#define RATE_ROLL_P_VAL         0.025f
#define RATE_ROLL_I_VAL         0.01f
#define RATE_ROLL_D_VAL         0.0008f
#define RATE_ROLL_DW_VAL        0.5f
#define RATE_ROLL_IMAX_VAL      0.4f

#define RATE_PITCH_P_VAL        0.025f
#define RATE_PITCH_I_VAL        0.01f
#define RATE_PITCH_D_VAL        0.0008f
#define RATE_PITCH_DW_VAL       0.5f
#define RATE_PITCH_IMAX_VAL     0.4f

#define RATE_YAW_P_VAL          0.15f
#define RATE_YAW_I_VAL          0.1f
#define RATE_YAW_D_VAL          0.f
#define RATE_YAW_DW_VAL         0.5f
#define RATE_YAW_IMAX_VAL       0.4f

/* 位置控制参数 */
#define POS_XY_P                1.0f

#define VEL_XY_P                0.1f
#define VEL_XY_I                0.05f
#define VEL_XY_D                0.01f
#define VEL_XY_DW               0.6f
#define VEL_XY_IMAX             0.5f

#define POS_Z_P                 1.0f

#define VEL_Z_P                 0.3f
#define VEL_Z_I                 0.5f
#define VEL_Z_D                 0.1f
#define VEL_Z_DW                0.3f
#define VEL_Z_IMAX              1.0f

/*========================== 控制参数名称宏 ==========================*/

#define ATT_ROLL_P_NAME        "ATT_ROLL_P"
#define ATT_PITCH_P_NAME       "ATT_PITCH_P"
#define ATT_YAW_P_NAME         "ATT_YAW_P"

#define RATE_ROLL_P_NAME       "RATE_ROLL_P"
#define RATE_ROLL_I_NAME       "RATE_ROLL_I"
#define RATE_ROLL_D_NAME       "RATE_ROLL_D"
#define RATE_ROLL_DW_NAME      "RATE_ROLL_DW"
#define RATE_ROLL_IMAX_NAME    "RATE_ROLL_IMAX"

#define RATE_PITCH_P_NAME       "RATE_PITCH_P"
#define RATE_PITCH_I_NAME       "RATE_PITCH_I"
#define RATE_PITCH_D_NAME       "RATE_PITCH_D"
#define RATE_PITCH_DW_NAME      "RATE_PITCH_DW"
#define RATE_PITCH_IMAX_NAME    "RATE_PITCH_IMAX"

#define RATE_YAW_P_NAME         "RATE_YAW_P"
#define RATE_YAW_I_NAME         "RATE_YAW_I"
#define RATE_YAW_D_NAME         "RATE_YAW_D"
#define RATE_YAW_DW_NAME        "RATE_YAW_DW"
#define RATE_YAW_IMAX_NAME      "RATE_YAW_IMAX"

#define POS_XY_P_NAME           "POS_XY_P"

#define VEL_XY_P_NAME           "VEL_XY_P"
#define VEL_XY_I_NAME           "VEL_XY_I"
#define VEL_XY_D_NAME           "VEL_XY_D"
#define VEL_XY_DW_NAME          "VEL_XY_DW"
#define VEL_XY_IMAX_NAME        "VEL_XY_IMAX"

#define POS_Z_P_NAME           "POS_Z_P"

#define VEL_Z_P_NAME           "VEL_Z_P"
#define VEL_Z_I_NAME           "VEL_Z_I"
#define VEL_Z_D_NAME           "VEL_Z_D"
#define VEL_Z_DW_NAME          "VEL_Z_DW"
#define VEL_Z_IMAX_NAME        "VEL_Z_IMAX"

/*========================== 传感器校准参数名称 ==========================*/

#define ACC_CALIB_STATUS_NAME   "ACC_CALIB_STATUS"
#define ACC_OFFSET_X_NAME       "ACC_OFFSET_X"
#define ACC_OFFSET_Y_NAME       "ACC_OFFSET_Y"
#define ACC_OFFSET_Z_NAME       "ACC_OFFSET_Z"

#define GYRO_CALIB_STATUS_NAME  "GYRO_CALIB_STATUS"
#define GYRO_OFFSET_X_NAME      "GYRO_OFFSET_X"
#define GYRO_OFFSET_Y_NAME      "GYRO_OFFSET_Y"
#define GYRO_OFFSET_Z_NAME      "GYRO_OFFSET_Z"

#define MAG_CALIB_STATUS_NAME   "MAG_CALIB_STATUS"
#define MAG_OFFSET_X_NAME       "MAG_OFFSET_X"
#define MAG_OFFSET_Y_NAME       "MAG_OFFSET_Y"
#define MAG_OFFSET_Z_NAME       "MAG_OFFSET_Z"
#define MAG_SCALE_X_NAME        "MAG_SCALE_X"
#define MAG_SCALE_Y_NAME        "MAG_SCALE_Y"
#define MAG_SCALE_Z_NAME        "MAG_SCALE_Z"
#define MAG_RADIUS_NAME         "MAG_RADIUS"

#endif /* _BOARD_H_ */
