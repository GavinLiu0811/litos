/**
 * @file    board.h
 * @brief   GLBoard 板级配置头文件 (STM32F405)
 * @author  litos 团队
 * @date    2024
 *
 * @par ChangeLog:
 * - 初始版本：定义 PILink 板 ID、外设映射、PID 参数默认值及参数名称宏
 *
 * @note 该文件为 GLBoard 飞控板定义板级硬件映射和默认控制参数。
 */

#ifndef _BOARD_H_
#define _BOARD_H_

/*========================== 板级标识 ==========================*/

/** @brief PILink 板级 ID，用于飞控链路标识 */
#define  PILINK_BOARD_ID   0x02

/*========================== 外设设备映射 ==========================*/

/** @brief PILink 设备路径：ttyS6 (USART6) */
#define  PILINK_DEVICE    "ttyS6"
/** @brief SBUS 接收机设备路径：ttyS4 (UART4) */
#define  SBUS_DEVICE      "ttyS4"
/** @brief 控制台 Shell 设备路径：ttyS1 (USART1) */
#define  SHELL_DEVICE     "ttyS1"
/** @brief GPS 设备路径：ttyS5 (UART5) */
#define  GPS_DEVICE       "ttyS5"

/*========================== IMU 安装旋转 ==========================*/

/** @brief IMU1 安装旋转角度：ROLL 180° + YAW 90° */
#define  IMU1_ROTATION           ROTATION_ROLL_180_YAW_90
/** @brief IMU2 安装旋转角度：无旋转 */
#define  IMU2_ROTATION           ROTATION_NONE
/** @brief IMU3 安装旋转角度：无旋转 */
#define  IMU3_ROTATION           ROTATION_NONE
/** @brief IMU4 安装旋转角度：无旋转 */
#define  IMU4_ROTATION           ROTATION_NONE

/*========================== PWM 输出通道 ==========================*/

/** @brief PWM 输出通道总数 */
#define PWM_OUTPUT_CHANNEL_NUM   6

/**
 * @brief 执行器力矩混控矩阵（外部引用）
 * @note  矩阵维度为 [PWM_OUTPUT_CHANNEL_NUM][3]，
 *        每行对应一个通道在 Roll/Pitch/Yaw 上的力矩分配系数
 */
extern const float actuator_torque_mix_matrix[PWM_OUTPUT_CHANNEL_NUM][3];

/**
 * @brief 执行器力混控矩阵（外部引用）
 * @note  矩阵维度为 [PWM_OUTPUT_CHANNEL_NUM][3]，
 *        每行对应一个通道在 X/Y/Z 方向上的力的分配系数
 */
extern const float actuator_force_mix_matrix[PWM_OUTPUT_CHANNEL_NUM][3];

/*========================== 姿态/位置/速度控制参数默认值 ==========================*/

/** @brief 手动模式最大倾斜角度 (弧度) */
#define  MANUAL_ATT_MAX          (45.f / 57.29f)

/** @brief 姿态控制 - Roll 通道 P 增益 */
#define  ATT_ROLL_P_VAL          6.5f
/** @brief 姿态控制 - Pitch 通道 P 增益 */
#define  PITCH_ROLL_P_VAL        6.5f
/** @brief 姿态控制 - Yaw 通道 P 增益 */
#define  YAW_ROLL_P_VAL          3.5f

/** @brief 角速率控制 - Roll 通道 P 增益 */
#define  RATE_ROLL_P_VAL         0.04f
/** @brief 角速率控制 - Roll 通道 I 增益 */
#define  RATE_ROLL_I_VAL         0.02f
/** @brief 角速率控制 - Roll 通道 D 增益 */
#define  RATE_ROLL_D_VAL         0.001f
/** @brief 角速率控制 - Roll 通道 D 微分加权 */
#define  RATE_ROLL_DW_VAL        0.5f
/** @brief 角速率控制 - Roll 通道 I 积分限幅 */
#define  RATE_ROLL_IMAX_VAL      0.4f

/** @brief 角速率控制 - Pitch 通道 P 增益 */
#define  RATE_PITCH_P_VAL        0.04f
/** @brief 角速率控制 - Pitch 通道 I 增益 */
#define  RATE_PITCH_I_VAL        0.02f
/** @brief 角速率控制 - Pitch 通道 D 增益 */
#define  RATE_PITCH_D_VAL        0.001f
/** @brief 角速率控制 - Pitch 通道 D 微分加权 */
#define  RATE_PITCH_DW_VAL       0.5f
/** @brief 角速率控制 - Pitch 通道 I 积分限幅 */
#define  RATE_PITCH_IMAX_VAL     0.4f

/** @brief 角速率控制 - Yaw 通道 P 增益 */
#define  RATE_YAW_P_VAL          0.1f
/** @brief 角速率控制 - Yaw 通道 I 增益 */
#define  RATE_YAW_I_VAL          0.1f
/** @brief 角速率控制 - Yaw 通道 D 增益 */
#define  RATE_YAW_D_VAL          0.0f
/** @brief 角速率控制 - Yaw 通道 D 微分加权 */
#define  RATE_YAW_DW_VAL         0.5f
/** @brief 角速率控制 - Yaw 通道 I 积分限幅 */
#define  RATE_YAW_IMAX_VAL       0.4f

/** @brief 位置控制 - XY 平面 P 增益 */
#define  POS_XY_P                1.0f

/** @brief 速度控制 - XY 平面 P 增益 */
#define  VEL_XY_P                0.3f
/** @brief 速度控制 - XY 平面 I 增益 */
#define  VEL_XY_I                0.1f
/** @brief 速度控制 - XY 平面 D 增益 */
#define  VEL_XY_D                0.03f
/** @brief 速度控制 - XY 平面 D 微分加权 */
#define  VEL_XY_DW               0.6f
/** @brief 速度控制 - XY 平面 I 积分限幅 */
#define  VEL_XY_IMAX             0.5f

/** @brief 位置控制 - Z 轴 P 增益 */
#define  POS_Z_P                 1.0f

/** @brief 速度控制 - Z 轴 P 增益 */
#define  VEL_Z_P                 0.4f
/** @brief 速度控制 - Z 轴 I 增益 */
#define  VEL_Z_I                 0.5f
/** @brief 速度控制 - Z 轴 D 增益 */
#define  VEL_Z_D                 0.007f
/** @brief 速度控制 - Z 轴 D 微分加权 */
#define  VEL_Z_DW                0.2f
/** @brief 速度控制 - Z 轴 I 积分限幅 */
#define  VEL_Z_IMAX              1.0f

/*========================== 控制参数名称宏 ==========================*/

/** @brief 姿态 Roll P 参数名称 */
#define  ATT_ROLL_P_NAME        "ATT_ROLL_P"
/** @brief 姿态 Pitch P 参数名称 */
#define  ATT_PITCH_P_NAME       "ATT_PITCH_P"
/** @brief 姿态 Yaw P 参数名称 */
#define  ATT_YAW_P_NAME         "ATT_YAW_P"

/** @brief 角速率 Roll P 参数名称 */
#define  RATE_ROLL_P_NAME       "RATE_ROLL_P"
/** @brief 角速率 Roll I 参数名称 */
#define  RATE_ROLL_I_NAME       "RATE_ROLL_I"
/** @brief 角速率 Roll D 参数名称 */
#define  RATE_ROLL_D_NAME       "RATE_ROLL_D"
/** @brief 角速率 Roll D 微分加权参数名称 */
#define  RATE_ROLL_DW_NAME      "RATE_ROLL_DW"
/** @brief 角速率 Roll I 积分限幅参数名称 */
#define  RATE_ROLL_IMAX_NAME    "RATE_ROLL_IMAX"

/** @brief 角速率 Pitch P 参数名称 */
#define  RATE_PITCH_P_NAME       "RATE_PITCH_P"
/** @brief 角速率 Pitch I 参数名称 */
#define  RATE_PITCH_I_NAME       "RATE_PITCH_I"
/** @brief 角速率 Pitch D 参数名称 */
#define  RATE_PITCH_D_NAME       "RATE_PITCH_D"
/** @brief 角速率 Pitch D 微分加权参数名称 */
#define  RATE_PITCH_DW_NAME      "RATE_PITCH_DW"
/** @brief 角速率 Pitch I 积分限幅参数名称 */
#define  RATE_PITCH_IMAX_NAME    "RATE_PITCH_IMAX"

/** @brief 角速率 Yaw P 参数名称 */
#define  RATE_YAW_P_NAME         "RATE_YAW_P"
/** @brief 角速率 Yaw I 参数名称 */
#define  RATE_YAW_I_NAME         "RATE_YAW_I"
/** @brief 角速率 Yaw D 参数名称 */
#define  RATE_YAW_D_NAME         "RATE_YAW_D"
/** @brief 角速率 Yaw D 微分加权参数名称 */
#define  RATE_YAW_DW_NAME        "RATE_YAW_DW"
/** @brief 角速率 Yaw I 积分限幅参数名称 */
#define  RATE_YAW_IMAX_NAME      "RATE_PITCH_IMAX"

/** @brief 位置控制 XY P 参数名称 */
#define  POS_XY_P_NAME           "POS_XY_P"

/** @brief 速度控制 XY P 参数名称 */
#define  VEL_XY_P_NAME           "VEL_XY_P"
/** @brief 速度控制 XY I 参数名称 */
#define  VEL_XY_I_NAME           "VEL_XY_I"
/** @brief 速度控制 XY D 参数名称 */
#define  VEL_XY_D_NAME           "VEL_XY_D"
/** @brief 速度控制 XY D 微分加权参数名称 */
#define  VEL_XY_DW_NAME          "VEL_XY_DW"
/** @brief 速度控制 XY I 积分限幅参数名称 */
#define  VEL_XY_IMAX_NAME        "VEL_XY_IMAX"

/** @brief 位置控制 Z P 参数名称 */
#define  POS_Z_P_NAME           "POS_Z_P"

/** @brief 速度控制 Z P 参数名称 */
#define  VEL_Z_P_NAME           "VEL_Z_P"
/** @brief 速度控制 Z I 参数名称 */
#define  VEL_Z_I_NAME           "VEL_Z_I"
/** @brief 速度控制 Z D 参数名称 */
#define  VEL_Z_D_NAME           "VEL_Z_D"
/** @brief 速度控制 Z D 微分加权参数名称 */
#define  VEL_Z_DW_NAME          "VEL_Z_DW"
/** @brief 速度控制 Z I 积分限幅参数名称 */
#define  VEL_Z_IMAX_NAME        "VEL_Z_IMAX"

/*========================== 传感器校准参数名称 ==========================*/

/** @brief 加速度计校准状态参数名称 */
#define  ACC_CALIB_STATUS_NAME   "ACC_CALIB_STATUS"
/** @brief 加速度计 X 轴零偏参数名称 */
#define  ACC_OFFSET_X_NAME       "ACC_OFFSET_X"
/** @brief 加速度计 Y 轴零偏参数名称 */
#define  ACC_OFFSET_Y_NAME       "ACC_OFFSET_Y"
/** @brief 加速度计 Z 轴零偏参数名称 */
#define  ACC_OFFSET_Z_NAME       "ACC_OFFSET_Z"

/** @brief 陀螺仪校准状态参数名称 */
#define  GYRO_CALIB_STATUS_NAME  "GYRO_CALIB_STATUS"
/** @brief 陀螺仪 X 轴零偏参数名称 */
#define  GYRO_OFFSET_X_NAME      "GYRO_OFFSET_X"
/** @brief 陀螺仪 Y 轴零偏参数名称 */
#define  GYRO_OFFSET_Y_NAME      "GYRO_OFFSET_Y"
/** @brief 陀螺仪 Z 轴零偏参数名称 */
#define  GYRO_OFFSET_Z_NAME      "GYRO_OFFSET_Z"

/** @brief 磁力计校准状态参数名称 */
#define  MAG_CALIB_STATUS_NAME   "MAG_CALIB_STATUS"
/** @brief 磁力计 X 轴零偏参数名称 */
#define  MAG_OFFSET_X_NAME       "MAG_OFFSET_X"
/** @brief 磁力计 Y 轴零偏参数名称 */
#define  MAG_OFFSET_Y_NAME       "MAG_OFFSET_Y"
/** @brief 磁力计 Z 轴零偏参数名称 */
#define  MAG_OFFSET_Z_NAME       "MAG_OFFSET_Z"
/** @brief 磁力计 X 轴缩放参数名称 */
#define  MAG_SCALE_X_NAME        "MAG_SCALE_X"
/** @brief 磁力计 Y 轴缩放参数名称 */
#define  MAG_SCALE_Y_NAME        "MAG_SCALE_Y"
/** @brief 磁力计 Z 轴缩放参数名称 */
#define  MAG_SCALE_Z_NAME        "MAG_SCALE_Z"
/** @brief 磁力计硬铁校准半径参数名称 */
#define  MAG_RADIUS_NAME         "MAG_RADIUS"

#endif /* _BOARD_H_ */
