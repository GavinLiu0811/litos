#ifndef _BOARD_H_
#define _BOARD_H_

#define  PILINK_BOARD_ID   0x02

#define  SHELL_DEVICE   "ttyS1"
#define  SBUS_DEVICE    "ttyS4"

#define  IMU1_ROTATION           ROTATION_ROLL_180_YAW_90
#define  IMU2_ROTATION           ROTATION_ROLL_180_YAW_90
#define  IMU3_ROTATION           ROTATION_NONE
#define  IMU4_ROTATION           ROTATION_NONE

#define  MANUAL_ATT_MAX          (45.f / 57.29f)

#define  ATT_ROLL_P_VAL          6.5f
#define  PITCH_ROLL_P_VAL        6.5f
#define  YAW_ROLL_P_VAL          3.5f

#define  RATE_ROLL_P_VAL         0.025f
#define  RATE_ROLL_I_VAL         0.01f
#define  RATE_ROLL_D_VAL         0.0008f
#define  RATE_ROLL_DW_VAL        0.5f
#define  RATE_ROLL_IMAX_VAL      0.4f

#define  RATE_PITCH_P_VAL        0.025f
#define  RATE_PITCH_I_VAL        0.01f
#define  RATE_PITCH_D_VAL        0.0008f
#define  RATE_PITCH_DW_VAL       0.5f
#define  RATE_PITCH_IMAX_VAL     0.4f

#define  RATE_YAW_P_VAL          0.2f
#define  RATE_YAW_I_VAL          0.1f
#define  RATE_YAW_D_VAL          0.0f
#define  RATE_YAW_DW_VAL         0.5f
#define  RATE_YAW_IMAX_VAL       0.4f

#define LEG_CHANNEL_LEFT_UP       0
#define LEG_CHANNEL_LEFT_DOWN     1
#define LEG_CHANNEL_RIGHT_UP      2
#define LEG_CHANNEL_RIGHT_DOWN    3

#define  LEG_POS_LEFT_UP_MAX     0.75f 
#define  LEG_POS_LEFT_UP_MIN     0.45f

#define  LEG_POS_LEFT_DOWN_MAX   0.8f
#define  LEG_POS_LEFT_DOWN_MIN   0.53f

#define  LEG_POS_RIGHT_UP_MAX    0.75f
#define  LEG_POS_RIGHT_UP_MIN    0.45f

#define  LEG_POS_RIGHT_DOWN_MAX  0.675f
#define  LEG_POS_RIGHT_DOWN_MIN  0.4f

#define  ACC_CALIB_STATUS_NAME   "ACC_CALIB_STATUS"
#define  ACC_OFFSET_X_NAME       "ACC_OFFSET_X"
#define  ACC_OFFSET_Y_NAME       "ACC_OFFSET_Y"
#define  ACC_OFFSET_Z_NAME       "ACC_OFFSET_Z"

#define  GYRO_CALIB_STATUS_NAME  "GYRO_CALIB_STATUS"
#define  GYRO_OFFSET_X_NAME      "GYRO_OFFSET_X"
#define  GYRO_OFFSET_Y_NAME      "GYRO_OFFSET_Y"
#define  GYRO_OFFSET_Z_NAME      "GYRO_OFFSET_Z"

#define  MAG_CALIB_STATUS_NAME   "MAG_CALIB_STATUS"
#define  MAG_OFFSET_X_NAME       "MAG_OFFSET_X"
#define  MAG_OFFSET_Y_NAME       "MAG_OFFSET_Y"
#define  MAG_OFFSET_Z_NAME       "MAG_OFFSET_Z"
#define  MAG_SCALE_X_NAME        "MAG_SCALE_X"
#define  MAG_SCALE_Y_NAME        "MAG_SCALE_Y"
#define  MAG_SCALE_Z_NAME        "MAG_SCALE_Z"
#define  MAG_RADIUS_NAME         "MAG_RADIUS"

#endif
