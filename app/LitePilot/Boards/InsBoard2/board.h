#ifndef _BOARD_H_
#define _BOARD_H_

#define  SHELL_DEVICE     "ttyS3"
#define  MAVLINK_DEVICE   "ttyS1"

#define  ATT_ROLL_P_VAL          6.5f
#define  PITCH_ROLL_P_VAL        6.5f
#define  YAW_ROLL_P_VAL          2.8f

#define  RATE_ROLL_P_VAL         0.08f
#define  RATE_ROLL_I_VAL         0.1f
#define  RATE_ROLL_D_VAL         0.004f
#define  RATE_ROLL_DW_VAL        0.5f
#define  RATE_ROLL_IMAX_VAL      0.4f

#define  RATE_PITCH_P_VAL        0.08f
#define  RATE_PITCH_I_VAL        0.1f
#define  RATE_PITCH_D_VAL        0.004f
#define  RATE_PITCH_DW_VAL       0.5f
#define  RATE_PITCH_IMAX_VAL     0.4f

#define  RATE_YAW_P_VAL          0.2f
#define  RATE_YAW_I_VAL          0.1f
#define  RATE_YAW_D_VAL          0.f
#define  RATE_YAW_DW_VAL         0.5f
#define  RATE_YAW_IMAX_VAL       0.5f

#define  POS_XY_P                1.0f

#define  VEL_XY_P                0.1f
#define  VEL_XY_I                0.05f
#define  VEL_XY_D                0.01f
#define  VEL_XY_DW               0.6f
#define  VEL_XY_IMAX             0.5f

#define  POS_Z_P                 1.0f

#define  VEL_Z_P                 0.3f
#define  VEL_Z_I                 0.5f
#define  VEL_Z_D                 0.2f
#define  VEL_Z_DW                0.3f
#define  VEL_Z_IMAX              1.0f

#define  ATT_ROLL_P_NAME        "ATT_ROLL_P"
#define  ATT_PITCH_P_NAME       "ATT_PITCH_P"
#define  ATT_YAW_P_NAME         "ATT_YAW_P"


#define  RATE_ROLL_P_NAME       "RATE_ROLL_P"
#define  RATE_ROLL_I_NAME       "RATE_ROLL_I"
#define  RATE_ROLL_D_NAME       "RATE_ROLL_D"
#define  RATE_ROLL_DW_NAME      "RATE_ROLL_DW"
#define  RATE_ROLL_IMAX_NAME    "RATE_ROLL_IMAX"

#define  RATE_PITCH_P_NAME       "RATE_PITCH_P"
#define  RATE_PITCH_I_NAME       "RATE_PITCH_I"
#define  RATE_PITCH_D_NAME       "RATE_PITCH_D"
#define  RATE_PITCH_DW_NAME      "RATE_PITCH_DW"
#define  RATE_PITCH_IMAX_NAME    "RATE_PITCH_IMAX"

#define  RATE_YAW_P_NAME         "RATE_YAW_P"
#define  RATE_YAW_I_NAME         "RATE_YAW_I"
#define  RATE_YAW_D_NAME         "RATE_YAW_D"
#define  RATE_YAW_DW_NAME        "RATE_YAW_DW"
#define  RATE_YAW_IMAX_NAME      "RATE_PITCH_IMAX"

#define  POS_XY_P_NAME           "POS_XY_P"

#define  VEL_XY_P_NAME           "VEL_XY_P"
#define  VEL_XY_I_NAME           "VEL_XY_I"
#define  VEL_XY_D_NAME           "VEL_XY_D"
#define  VEL_XY_DW_NAME          "VEL_XY_DW"
#define  VEL_XY_IMAX_NAME        "VEL_XY_IMAX"

#define  POS_Z_P_NAME           "POS_Z_P"

#define  VEL_Z_P_NAME           "VEL_Z_P"
#define  VEL_Z_I_NAME           "VEL_Z_I"
#define  VEL_Z_D_NAME           "VEL_Z_D"
#define  VEL_Z_DW_NAME          "VEL_Z_DW"
#define  VEL_Z_IMAX_NAME        "VEL_Z_IMAX"

#endif
