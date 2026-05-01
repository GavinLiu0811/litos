/**
 * @file    ICM20789_baro.c
 * @brief   ICM-20789 气压传感器 I2C 驱动
 * @author  litos Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - v1.0: 初始版本
 *
 * @details ICM-20789 是集成式气压/温度传感器，
 *          通过 I2C 通信。本驱动实现传感器初始化、
 *          校准参数读取、测量触发及数据转换。
 */

#include "hal_i2c.h"
#include <stdbool.h>
#include <stdint.h>
#include <hal_sensor.h>

/* Forward declarations for functions from hal_i2c.h not visible to cppcheck */
int32_t hal_i2c_transfer(struct hal_dev_s *dev, struct hal_i2c_msg_s *msg, int32_t count);
int32_t hal_i2c_device_register(struct hal_i2c_dev_s *dev, const char *name, int32_t flags);

/**
 * @name ICM-20789 Command Codes
 * @brief 16-bit 命令码定义
 * @{
 */
enum {
    ICM20789_BARO_MEASURE_TP_LP    = 0x609CU, /**< 低压模式：温度+压力测量 */
    ICM20789_BARO_MEASURE_TP_N     = 0x6825U, /**< 普通模式：温度+压力测量 */
    ICM20789_BARO_MEASURE_TP_LN    = 0x70DFU, /**< 低噪声模式：温度+压力测量 */
    ICM20789_BARO_MEASURE_TP_ULN   = 0x7866U, /**< 超低噪声模式：温度+压力测量 */
    ICM20789_BARO_MEASURE_PT_LP    = 0x401AU, /**< 低压模式：压力+温度测量 */
    ICM20789_BARO_MEASURE_PT_N     = 0x48A3U, /**< 普通模式：压力+温度测量 */
    ICM20789_BARO_MEASURE_PT_LN    = 0x5059U, /**< 低噪声模式：压力+温度测量 */
    ICM20789_BARO_MEASURE_PT_ULN   = 0x58E0U, /**< 超低噪声模式：压力+温度测量 */
    ICM20789_BARO_RESET            = 0x805DU, /**< 软复位命令 */
    ICM20789_BARO_READ_ID          = 0xEFC8U, /**< 读取设备 ID 命令 */
};
/** @} */

/**
 * @struct  icm20789_baro_param_s
 * @brief   ICM-20789 气压传感器参数结构体
 */
struct icm20789_baro_param_s {
    float sensor_constants[4]; /**< 传感器校准常数 [4] */
    float p_Pa_calib[3];      /**< 校准压力参考点 (Pa) */
    float LUT_Lower;           /**< LUT 下限值 */
    float LUT_Upper;           /**< LUT 上限值 */
    float quadr_factor;        /**< 二次项因子 */
    float offst_factor;        /**< 偏移因子 */
};

/**
 * @brief  通过 I2C 向 ICM-20789 发送 16-bit 命令
 * @param[in] dev  HAL 设备指针
 * @param[in] cmd  16-bit 命令码
 * @retval 1  成功
 * @retval 0  发送失败
 */
static int32_t icm20789_i2c_send_cmd(struct hal_dev_s *dev, uint16_t cmd)
{
    struct hal_i2c_msg_s msg;
    uint8_t buf[2];
    int32_t ret;
    int32_t xfer_ret;

    buf[0] = (uint8_t)(cmd / 256U);
    buf[1] = (uint8_t)(cmd % 256U);

    msg.buff = buf;
    msg.length = 2;
    msg.flags = (uint32_t)HAL_I2C_WR;

    xfer_ret = (int32_t)hal_i2c_transfer(dev, &msg, 1);
    if (xfer_ret > 0) {
        ret = 1;
    } else {
        ret = 0;
    }
    return ret;
}

/**
 * @brief  从 ICM-20789 读取传感器校准常数（4 个系数）
 * @param[in] dev  HAL 设备指针
 * @retval 0  成功
 * @retval 1  读取失败
 */
static int32_t icm20789_i2c_read_param(struct hal_dev_s *dev)
{
    struct hal_i2c_msg_s msg;
    /* cppcheck-suppress misra-c2012-11.5 */
    struct hal_i2c_dev_s *i2c_dev = (struct hal_i2c_dev_s *)dev;
    /* cppcheck-suppress misra-c2012-11.5 */
    struct icm20789_baro_param_s *param = (struct icm20789_baro_param_s *)i2c_dev->user_data;
    int32_t i;
    int16_t temp;
    uint8_t buf[5];
    int32_t ret;
    int done;

    ret = 0;

    buf[0] = 0xC5U;
    buf[1] = 0x95U;
    buf[2] = 0x00U;
    buf[3] = 0x66U;
    buf[4] = 0x9CU;

    msg.buff = buf;
    msg.length = 5;
    msg.flags = (uint32_t)HAL_I2C_WR;

    if (hal_i2c_transfer(dev, &msg, 1) >= 0) {
        for (i = 0; i < 4; i++) {
            int32_t xfer_ret;

            done = 0;
            buf[0] = 0xC7U;
            buf[1] = 0xF7U;
            msg.buff = buf;
            msg.length = 2;
            msg.flags = (uint32_t)HAL_I2C_WR;
            xfer_ret = (int32_t)hal_i2c_transfer(dev, &msg, 1);
            if (xfer_ret < 0) {
                ret = 1;
                done = 1;
            }

            if (done == 0) {
                msg.buff = buf;
                msg.length = 3;
                msg.flags = (uint32_t)HAL_I2C_RD;
                xfer_ret = (int32_t)hal_i2c_transfer(dev, &msg, 1);
                if (xfer_ret < 0) {
                    ret = 1;
                    done = 1;
                }
            }

            if (done != 0) {
                break;
            }
            {
                uint16_t raw_temp;
                raw_temp = ((uint16_t)buf[0] << 8U) | (uint16_t)buf[1];
                temp = (int16_t)raw_temp;
            }
            param->sensor_constants[i] = (float)temp;
        }
    } else {
        ret = 1;
    }

    return ret;
}

/**
 * @brief  通过 I2C 从 ICM-20789 接收指定长度的数据
 * @param[in]  dev  HAL 设备指针
 * @param[out] buf  数据缓冲区
 * @param[in]  len  接收字节数
 * @retval 1  成功
 * @retval 0  接收失败
 */
static int32_t icm20789_i2c_recv_data(struct hal_dev_s *dev, uint8_t *buf, uint8_t len)
{
    struct hal_i2c_msg_s msg;
    int32_t ret;
    int32_t xfer_ret;

    msg.buff = buf;
    msg.length = len;
    msg.flags = (uint32_t)HAL_I2C_RD;

    xfer_ret = (int32_t)hal_i2c_transfer(dev, &msg, 1);
    if (xfer_ret > 0) {
        ret = 1;
    } else {
        ret = 0;
    }
    return ret;
}

/**
 * @brief  ICM-20789 气压传感器初始化：读取 ID、设置校准参数
 * @param[in] dev  HAL 设备指针
 * @retval 0  成功（ID 匹配）
 * @retval -1 ID 不匹配或初始化失败
 */
static int icm20789_baro_init(struct hal_dev_s *dev)
{
    int32_t ret;
    uint8_t buf[2];
    /* cppcheck-suppress misra-c2012-11.5 */
    struct hal_i2c_dev_s *i2c_dev = (struct hal_i2c_dev_s *)dev;
    /* cppcheck-suppress misra-c2012-11.5 */
    struct icm20789_baro_param_s *param = (struct icm20789_baro_param_s *)i2c_dev->user_data;
    uint32_t lut_shift;

    ret = -1;
    (void)icm20789_i2c_send_cmd(dev, (uint16_t)ICM20789_BARO_READ_ID);
    (void)icm20789_i2c_recv_data(dev, buf, 2);

    if (((unsigned int)buf[1] & 0x3FU) == 0x08U) {
        param->p_Pa_calib[0] = 45000.0f;
        param->p_Pa_calib[1] = 80000.0f;
        param->p_Pa_calib[2] = 105000.0f;
        lut_shift = 1U << 20U;
        param->LUT_Lower = 3.5f * (float)lut_shift;
        param->LUT_Upper = 11.5f * (float)lut_shift;
        param->quadr_factor = 1.0f / 16777216.0f;
        param->offst_factor = 2048.0f;

        (void)icm20789_i2c_read_param(dev);
        ret = 0;
    }

    return (int)ret;
}

/**
 * @brief  打开 ICM-20789 气压传感器设备
 * @param[in] dev    HAL 设备指针（未使用）
 * @param[in] oflag  打开标志（未使用）
 * @retval 0  总是成功
 */
static int icm20789_baro_open(struct hal_dev_s *dev, uint16_t oflag)
{
    (void)dev;
    (void)oflag;
    return 0;
}

/**
 * @brief  计算气压转换常数 A、B、C（三段 LUT 插值法）
 * @param[in]  s      传感器参数（未使用）
 * @param[in]  p_Pa   压力校准参考点数组 [Pa]
 * @param[in]  p_LUT  LUT 参考点数组
 * @param[out] out    输出常数 [A, B, C]
 */
static void icm20789_baro_calculate_conversion_constants(struct icm20789_baro_param_s *s,
                                                   float *p_Pa, float *p_LUT, float *out)
{
    float A;
    float B;
    float C;

    (void)s;

    C = (p_LUT[0] * p_LUT[1] * (p_Pa[0] - p_Pa[1]) +
         p_LUT[1] * p_LUT[2] * (p_Pa[1] - p_Pa[2]) +
         p_LUT[2] * p_LUT[0] * (p_Pa[2] - p_Pa[0])) /
        (p_LUT[2] * (p_Pa[0] - p_Pa[1]) +
         p_LUT[0] * (p_Pa[1] - p_Pa[2]) +
         p_LUT[1] * (p_Pa[2] - p_Pa[0]));
    A = (p_Pa[0] * p_LUT[0] - p_Pa[1] * p_LUT[1] - (p_Pa[1] - p_Pa[0]) * C) / (p_LUT[0] - p_LUT[1]);
    B = (p_Pa[0] - A) * (p_LUT[0] + C);
    out[0] = A;
    out[1] = B;
    out[2] = C;
}

/**
 * @brief  处理 ICM-20789 原始数据，转换为压力 (Pa) 和温度 (degC)
 * @param[in]  s           传感器参数指针
 * @param[in]  p_LSB       压力原始值
 * @param[in]  T_LSB       温度原始值
 * @param[out] pressure    转换后的压力值 (Pa)
 * @param[out] temperature 转换后的温度值 (degC)
 * @retval 0  总是成功
 */
static int icm20789_baro_process_data(struct icm20789_baro_param_s *s, int p_LSB, int T_LSB,
                                float *pressure, float *temperature)
{
    float t;
    float s1_val;
    float s2_val;
    float s3_val;
    float in[3];
    float out[3];
    float A;
    float B;
    float C;
    int32_t t_diff;

    t_diff = T_LSB - 32768;
    t = (float)t_diff;
    s1_val = s->LUT_Lower + (s->sensor_constants[0] * t * t) * s->quadr_factor;
    s2_val = s->offst_factor * s->sensor_constants[3] + (s->sensor_constants[1] * t * t) * s->quadr_factor;
    s3_val = s->LUT_Upper + (s->sensor_constants[2] * t * t) * s->quadr_factor;
    in[0] = s1_val;
    in[1] = s2_val;
    in[2] = s3_val;
    icm20789_baro_calculate_conversion_constants(s, s->p_Pa_calib, in, out);
    A = out[0];
    B = out[1];
    C = out[2];
    *pressure = A + B / (C + (float)p_LSB);
    *temperature = -45.0f + (175.0f / 65536.0f) * (float)T_LSB;
    return 0;
}

/**
 * @brief  读取 ICM-20789 气压数据（触发测量后接收结果）
 * @param[in]  dev    HAL 设备指针
 * @param[out] buffer 输出缓冲区（baro_report_s 结构体）
 * @param[in]  size   缓冲区大小
 * @param[in]  pos    读取位置（未使用）
 * @return  成功返回 size，失败返回 -1
 */
static int icm20789_baro_read(struct hal_dev_s *dev, void *buffer, int size, int pos)
{
    /* cppcheck-suppress misra-c2012-11.5 */
    struct hal_i2c_dev_s *i2c_dev = (struct hal_i2c_dev_s *)dev;
    /* cppcheck-suppress misra-c2012-11.5 */
    struct icm20789_baro_param_s *param = (struct icm20789_baro_param_s *)i2c_dev->user_data;
    /* cppcheck-suppress misra-c2012-11.5 */
    struct baro_report_s *data = (struct baro_report_s *)buffer;
    uint8_t buff[9];
    uint32_t p_raw32;
    uint32_t t_raw32;
    int ret;

    (void)pos;

    if (size != (int)sizeof(struct baro_report_s)) {
        ret = -1;
    } else {
        (void)icm20789_i2c_recv_data(dev, buff, 9);

        p_raw32 = ((uint32_t)buff[0] << 16U) | ((uint32_t)buff[1] << 8U) | (uint32_t)buff[3];
        t_raw32 = ((uint32_t)buff[6] << 8U) | (uint32_t)buff[7];

        (void)icm20789_baro_process_data(param, (int)p_raw32, (int)t_raw32, &data->pressure, &data->temperature);

        data->pressure *= 0.001f;

        ret = size;
    }

    return ret;
}

/**
 * @brief  写 ICM-20789 设备（空操作）
 * @param[in] dev    HAL 设备指针（未使用）
 * @param[in] buffer 写数据缓冲区（未使用）
 * @param[in] size   数据大小
 * @param[in] pos    写位置（未使用）
 * @return  返回 size
 */
static int icm20789_baro_write(struct hal_dev_s *dev, const void *buffer, int size, int pos)
{
    (void)dev;
    (void)buffer;
    (void)pos;
    return size;
}

/**
 * @brief  ICM-20789 控制接口：触发测量
 * @param[in] dev   HAL 设备指针
 * @param[in] cmd   IOCTL 命令（支持 SENSOR_CMD_MEASURE）
 * @param[in] args  命令参数（未使用）
 * @retval 0  成功
 * @retval 非0 命令发送失败
 */
static int icm20789_baro_ioctl(struct hal_dev_s *dev, uint8_t cmd, void *args)
{
    int ret;

    ret = 0;
    (void)args;

    if (cmd == (uint8_t)SENSOR_CMD_MEASURE) {
        ret = (int)icm20789_i2c_send_cmd(dev, (uint16_t)ICM20789_BARO_MEASURE_PT_N);
    }

    return ret;
}

/**
 * @brief  关闭 ICM-20789 设备
 * @param[in] dev  HAL 设备指针（未使用）
 * @retval 0  总是成功
 */
static int icm20789_baro_close(struct hal_dev_s *dev)
{
    (void)dev;
    return 0;
}

/**
 * @brief  注册 ICM-20789 气压传感器到 HAL 框架
 * @retval 0  总是成功
 * @note   配置 I2C 地址 0x63，速率 400kHz
 */
/* cppcheck-suppress misra-c2012-8.4 */
int icm20789_baro_register(void)
{
    static struct hal_i2c_dev_s l_icm20789_baro;
    static struct icm20789_baro_param_s l_icm20789_baro_param;

    l_icm20789_baro.port      = 0U;
    l_icm20789_baro.address   = 0x63U;
    l_icm20789_baro.cfg.flags = (uint8_t)(HAL_I2C_WR | HAL_I2C_RD);
    l_icm20789_baro.cfg.speed = 400000U;
    l_icm20789_baro.cfg.width = 8U;

    l_icm20789_baro.dev.init  = icm20789_baro_init;
    l_icm20789_baro.dev.open  = icm20789_baro_open;
    l_icm20789_baro.dev.close = icm20789_baro_close;
    l_icm20789_baro.dev.read  = icm20789_baro_read;
    l_icm20789_baro.dev.write = icm20789_baro_write;
    l_icm20789_baro.dev.ioctl = icm20789_baro_ioctl;
    l_icm20789_baro.user_data = &l_icm20789_baro_param;

    (void)hal_i2c_device_register(&l_icm20789_baro, "icm20789-baro", HAL_O_RDWR | HAL_DEV_STANDALONE);
    return 0;
}
