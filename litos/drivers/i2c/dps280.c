/**
 * @file    dps280.c
 * @brief   DPS280 数字气压传感器 I2C 驱动
 * @author  litos Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - v1.0: 初始版本
 *
 * @details DPS280 是 Infineon 出品的高精度数字气压/温度传感器，
 *          支持 I2C 接口。本驱动提供校准系数读取、
 *          温度/气压测量、配置及数据转换功能。
 */

#include "hal_i2c.h"
#include <stdbool.h>
#include <stdint.h>
#include <hal_sensor.h>

/** @name Device Information */
/** @{ */
static const char * const VENDOR_NAME = "Infineon";
static const char * const DRIVER_NAME = "IFXDD";
static const char * const DEVICE_NAME = "Digital Barometric Pressure Sensor";
static const char * const DEVICE_MODEL_NAME = "DPS280";
static const double DEVICE_HW_VERSION = 1.0;
static const double DRIVER_VERSION = 1.0;
/** @} */

/**
 * @name Register Addresses and Bit Masks
 * @brief DPS280 寄存器地址、常量及校准系数用幂常量
 * @{
 */
enum {
    DEVICE_PROD_REV_ID                        = 0x10U,
    IFX_DPS280_PROD_REV_ID_REG_ADDR           = 0x0DU,
    IFX_DPS280_PROD_REV_ID_LEN                = 1U,
    IFX_DSPS280_PROD_REV_ID_VAL               = DEVICE_PROD_REV_ID,
    IFX_DPS280_SOFT_RESET_REG_ADDR            = 0x0CU,
    IFX_DPS280_SOFT_RESET_REG_DATA            = 0x09U,
    IFX_DPS280_SOFT_RESET_REG_LEN             = 1U,
    IFX_DPS280_SOFT_RESET_VERIFY_REG_ADDR     = 0x06U,
    IFX_DPS280_COEF_REG_ADDR                  = 0x10U,
    IFX_DPS280_COEF_LEN                       = 18U,
    IFX_DPS280_TMP_COEF_SRCE_REG_ADDR         = 0x28U,
    IFX_DPS280_TMP_COEF_SRCE_REG_LEN          = 1U,
    IFX_DPS280_TMP_COEF_SRCE_REG_POS_MASK     = 7U,
    IFX_DPS280_PSR_TMP_READ_REG_ADDR          = 0x00U,
    IFX_DPS280_PSR_TMP_READ_LEN               = 6U,
    IFX_DPS280_PRS_CFG_REG_ADDR               = 0x06U,
    IFX_DPS280_PRS_CFG_REG_LEN                = 1U,
    IFX_DPS280_TMP_CFG_REG_ADDR               = 0x07U,
    IFX_DPS280_TMP_CFG_REG_LEN                = 1U,
    IFX_DPS280_MEAS_CFG_REG_ADDR              = 0x08U,
    IFX_DPS280_MEAS_CFG_REG_LEN               = 1U,
    IFX_DPS280_CFG_REG_ADDR                   = 0x09U,
    IFX_DPS280_CFG_REG_LEN                    = 1U,
    IFX_DPS280_CFG_TMP_SHIFT_EN_SET_VAL       = 0x08U,
    IFX_DPS280_CFG_PRS_SHIFT_EN_SET_VAL       = 0x04U,
    IFX_DPS280_FIFO_READ_REG_ADDR             = 0x00U,
    IFX_DPS280_FIFO_REG_READ_LEN              = 3U,
    IFX_DPS280_FIFO_BYTES_PER_ENTRY           = 3U,
    IFX_DPS280_FIFO_FLUSH_REG_ADDR            = 0x0CU,
    IFX_DPS280_FIFO_FLUSH_REG_VAL             = 0x40U,
    IFX_DPS280_CFG_SPI_MODE_POS               = 0U,
    IFX_DPS280_CFG_SPI_MODE_3_WIRE_VAL        = 1U,
    IFX_DPS280_CFG_SPI_MODE_4_WIRE_VAL        = 0U,
    IFX_DPS280_CFG_FIFO_ENABLE_POS            = 1U,
    IFX_DPS280_CFG_FIFO_ENABLE_VAL            = 1U,
    IFX_DPS280_CFG_FIFO_DISABLE_VAL           = 0U,
    IFX_DPS280_CFG_INTR_PRS_ENABLE_POS        = 4U,
    IFX_DPS280_CFG_INTR_PRS_ENABLE_VAL        = 1U,
    IFX_DPS280_CFG_INTR_PRS_DISABLE_VAL       = 0U,
    IFX_DPS280_CFG_INTR_TEMP_ENABLE_POS       = 5U,
    IFX_DPS280_CFG_INTR_TEMP_ENABLE_VAL       = 1U,
    IFX_DPS280_CFG_INTR_TEMP_DISABLE_VAL      = 0U,
    IFX_DPS280_CFG_INTR_FIFO_FULL_ENABLE_POS  = 6U,
    IFX_DPS280_CFG_INTR_FIFO_FULL_ENABLE_VAL  = 1U,
    IFX_DPS280_CFG_INTR_FIFO_FULL_DISABLE_VAL = 0U,
    IFX_DPS280_CFG_INTR_LEVEL_TYP_SEL_POS     = 7U,
    IFX_DPS280_CFG_INTR_LEVEL_TYP_ACTIVE_H    = 1U,
    IFX_DPS280_CFG_INTR_LEVEL_TYP_ACTIVE_L    = 0U,
    IFX_DPS280_INTR_SOURCE_PRESSURE           = 0U,
    IFX_DPS280_INTR_SOURCE_TEMPERATURE        = 1U,
    IFX_DPS280_INTR_SOURCE_BOTH               = 2U,
    IFX_DPS280_INTR_STATUS_REG_ADDR           = 0x0AU,
    IFX_DPS280_INTR_STATUS_REG_LEN            = 1U,
    IFX_DPS280_INTR_DISABLE_ALL               = 0x8fU,
    POW_2_23_MINUS_1                          = 0x7FFFFFU,
    POW_2_24                                  = 0x1000000U,
    POW_2_15_MINUS_1                          = 0x7FFFU,
    POW_2_16                                  = 0x10000U,
    POW_2_11_MINUS_1                          = 0x7FFU,
    POW_2_12                                  = 0x1000U,
    POW_2_20                                  = 0x100000U,
    POW_2_19_MINUS_1                          = 524287U,
/** @} */
};

/**
 * @struct  dps280_cal_coeff_regs_s
 * @brief   DPS280 校准系数结构体，存储从 OTP 中读取的原始校准参数
 */
typedef struct {
    int16_t C0;   /**< 温度系数 C0 (12-bit, signed) */
    int16_t C1;   /**< 温度系数 C1 (12-bit, signed) */
    int32_t C00;  /**< 压力系数 C00 (20-bit, signed) */
    int32_t C10;  /**< 压力系数 C10 (20-bit, signed) */
    int16_t C01;  /**< 压力系数 C01 (16-bit, signed) */
    int16_t C11;  /**< 压力系数 C11 (16-bit, signed) */
    int16_t C20;  /**< 压力系数 C20 (16-bit, signed) */
    int16_t C21;  /**< 压力系数 C21 (16-bit, signed) */
    int16_t C30;  /**< 压力系数 C30 (16-bit, signed) */
} dps280_cal_coeff_regs_s;

/**
 * @enum   dps280_operating_modes_e
 * @brief  DPS280 工作模式枚举
 */
typedef enum {
    DPS280_MODE_IDLE                   = 0x00, /**< 空闲模式 */
    DPS280_MODE_COMMAND_PRESSURE       = 0x01, /**< 命令模式：单次压力测量 */
    DPS280_MODE_COMMAND_TEMPERATURE    = 0x02, /**< 命令模式：单次温度测量 */
    DPS280_MODE_BACKGROUND_PRESSURE    = 0x04, /**< 后台模式：连续压力测量 */
    DPS280_MODE_BACKGROUND_TEMPERATURE = 0x08, /**< 后台模式：连续温度测量 */
    DPS280_MODE_BACKGROUND_ALL         = 0x10, /**< 后台模式：连续压力+温度测量 */
} dps280_operating_modes_e;

/**
 * @enum   dps280_scaling_coeffs_e
 * @brief  过采样率对应的缩放系数，用于原始数据到物理值的转换
 */
typedef enum {
    OSR_SF_1   = 524288,  /**< OSR=1 缩放系数 */
    OSR_SF_2   = 1572864, /**< OSR=2 缩放系数 */
    OSR_SF_4   = 3670016, /**< OSR=4 缩放系数 */
    OSR_SF_8   = 7864320, /**< OSR=8 缩放系数 */
    OSR_SF_16  = 253952,  /**< OSR=16 缩放系数 */
    OSR_SF_32  = 516096,  /**< OSR=32 缩放系数 */
    OSR_SF_64  = 1040384, /**< OSR=64 缩放系数 */
    OSR_SF_128 = 2088960, /**< OSR=128 缩放系数 */
} dps280_scaling_coeffs_e;

/**
 * @enum   dps280_osr_e
 * @brief  过采样率 (OSR) 配置枚举
 */
typedef enum {
    OSR_1   = 0x00, /**< 过采样 1x */
    OSR_2   = 0x01, /**< 过采样 2x */
    OSR_4   = 0x02, /**< 过采样 4x */
    OSR_8   = 0x04, /**< 过采样 8x */
    OSR_16  = 0x08, /**< 过采样 16x */
    OSR_32  = 0x10, /**< 过采样 32x */
    OSR_64  = 0x20, /**< 过采样 64x */
    OSR_128 = 0x40, /**< 过采样 128x */
} dps280_osr_e;

/**
 * @enum   dps280_pm_rate_e
 * @brief  压力测量速率 (PM_Rate) 配置枚举
 */
typedef enum {
    PM_MR_1   = 0x00, /**< 1x 测量速率 */
    PM_MR_2   = 0x01, /**< 2x 测量速率 */
    PM_MR_4   = 0x02, /**< 4x 测量速率 */
    PM_MR_8   = 0x04, /**< 8x 测量速率 */
    PM_MR_16  = 0x08, /**< 16x 测量速率 */
    PM_MR_32  = 0x10, /**< 32x 测量速率 */
    PM_MR_64  = 0x20, /**< 64x 测量速率 */
    PM_MR_128 = 0x40, /**< 128x 测量速率 */
} dps280_pm_rate_e;

/**
 * @enum   dps280_tmp_rate_e
 * @brief  温度测量速率 (TMP_Rate) 配置枚举
 */
typedef enum {
    TMP_MR_1   = 0x00, /**< 1x 测量速率 */
    TMP_MR_2   = 0x01, /**< 2x 测量速率 */
    TMP_MR_4   = 0x02, /**< 4x 测量速率 */
    TMP_MR_8   = 0x04, /**< 8x 测量速率 */
    TMP_MR_16  = 0x08, /**< 16x 测量速率 */
    TMP_MR_32  = 0x10, /**< 32x 测量速率 */
    TMP_MR_64  = 0x20, /**< 64x 测量速率 */
    TMP_MR_128 = 0x40, /**< 128x 测量速率 */
} dps280_tmp_rate_e;

/**
 * @enum   dps280_temperature_src_e
 * @brief  温度传感器源选择
 */
typedef enum {
    TMP_EXT_ASIC = 0x00, /**< 使用 ASIC 内部温度 */
    TMP_EXT_MEMS = 0x80, /**< 使用 MEMS 温度 */
} dps280_temperature_src_e;

/** @name Default Configuration */
/** @{ */
#define IFX_DPS280_TEMPERATURE_OSR OSR_16  /**< 默认温度过采样率 */
#define IFX_DPS280_PRESSURE_OSR    OSR_16  /**< 默认压力过采样率 */
#define IFX_DPS280_TEMPERATURE_MR  TMP_MR_16 /**< 默认温度测量速率 */
#define IFX_DPS280_PRESSURE_MR     PM_MR_16  /**< 默认压力测量速率 */
/** @} */

/**
 * @struct  dps280_state
 * @brief   DPS280 驱动状态结构体，保存运行时配置和校准数据
 */
struct dps280_state {
    dps280_scaling_coeffs_e  tmp_osr_scale_coeff; /**< 温度缩放系数 */
    dps280_scaling_coeffs_e  prs_osr_scale_coeff; /**< 压力缩放系数 */
    dps280_cal_coeff_regs_s  calib_coeffs;        /**< 校准系数 */
    dps280_operating_modes_e dev_mode;            /**< 当前工作模式 */
    dps280_pm_rate_e         press_mr;            /**< 压力测量速率 */
    dps280_tmp_rate_e        temp_mr;             /**< 温度测量速率 */
    dps280_osr_e             temp_osr;            /**< 温度过采样率 */
    dps280_osr_e             press_osr;           /**< 压力过采样率 */
    dps280_temperature_src_e tmp_ext;             /**< 温度源选择 */
    uint8_t                  cfg_word;            /**< 配置寄存器缓存 */
    bool                     enable;              /**< 使能标志 */
    struct hal_dev_s        *dev;                 /**< HAL 设备指针 */
};

/**
 * @struct  dps280_report_s
 * @brief   DPS280 原始测量数据缓冲区（3字节压力 + 3字节温度）
 */
struct dps280_report_s {
    uint8_t pressure[3];    /**< 压力原始值 (3字节, big-endian) */
    uint8_t temperature[3]; /**< 温度原始值 (3字节, big-endian) */
};

/**
 * @brief  微秒级忙等待延时（简易软件延时）
 * @param[in] ms 延时的微秒数
 * @note   该延时函数通过嵌套循环实现，精度依赖于 CPU 频率
 */
static void dps280_delay_us(uint32_t ms)
{
    volatile int i;
    volatile int j;

    for (i = (int)ms; i > 0; i--)
    {
        for (j = 20; j > 0; j--)
        {
        }
    }
}

/**
 * @brief  根据过采样率 (OSR) 获取对应的缩放系数
 * @param[in] osr  过采样率枚举值
 * @return  对应的 dps280_scaling_coeffs_e 缩放系数
 */
static dps280_scaling_coeffs_e dps280_get_scaling_coef(dps280_osr_e osr)
{
    dps280_scaling_coeffs_e scaling_coeff;

    switch (osr)
    {
        case OSR_1:
            scaling_coeff = OSR_SF_1;
            break;
        case OSR_2:
            scaling_coeff = OSR_SF_2;
            break;
        case OSR_4:
            scaling_coeff = OSR_SF_4;
            break;
        case OSR_8:
            scaling_coeff = OSR_SF_8;
            break;
        case OSR_16:
            scaling_coeff = OSR_SF_16;
            break;
        case OSR_32:
            scaling_coeff = OSR_SF_32;
            break;
        case OSR_64:
            scaling_coeff = OSR_SF_64;
            break;
        case OSR_128:
            scaling_coeff = OSR_SF_128;
            break;
        default:
            scaling_coeff = OSR_SF_1;
            break;
    }

    return scaling_coeff;
}

/* Forward declarations for non-static functions */
int dps280_standby(struct dps280_state *drv_state);
int dps280_sensor_init(struct hal_dev_s *dev, struct dps280_state *drv_state);
int dps280_init(struct hal_dev_s *dev);
int dps280_open(struct hal_dev_s *dev, uint16_t oflag);
int dps280_close(struct hal_dev_s *dev);
int dps280_read(struct hal_dev_s *dev, void *buffer, int size, int pos);
int dps280_write(struct hal_dev_s *dev, const void *buffer, int size, int pos);
int dps280_ioctl(struct hal_dev_s *dev, uint8_t cmd, void *args);
int dps280_config(struct dps280_state *drv_state,
                  dps280_osr_e osr_temp,
                  dps280_tmp_rate_e mr_temp,
                  dps280_osr_e osr_press,
                  dps280_pm_rate_e mr_press,
                  dps280_temperature_src_e temp_src);
int dps280_register(void);

/**
 * @brief  从 DPS280 读取校准系数并完成符号扩展
 * @param[in,out] drv_state  驱动状态指针，读取的系数存入 calib_coeffs 成员
 * @retval 0  成功
 * @retval -1 参数无效或 I2C 通信失败
 */
static int dps280_read_calib_coeffs(struct dps280_state *drv_state)
{
    int32_t ret;
    uint8_t read_buffer[IFX_DPS280_COEF_LEN] = {0U};

    if (drv_state == NULL)
    {
        ret = -1;
    }
    else
    {
        ret = hal_i2c_read_from_addr(drv_state->dev, IFX_DPS280_COEF_REG_ADDR, read_buffer, IFX_DPS280_COEF_LEN);

        if (ret > 0)
        {
            {
                uint32_t tmp_uval = ((uint32_t)read_buffer[0] << 4U) + ((uint32_t)(read_buffer[1] >> 4U) & 0x0FU);
                drv_state->calib_coeffs.C0  = (int16_t)(int32_t)tmp_uval;
            }
            {
                uint32_t tmp_uval = (uint32_t)read_buffer[2] + (((uint32_t)read_buffer[1] & 0x0FU) << 8U);
                drv_state->calib_coeffs.C1  = (int16_t)(int32_t)tmp_uval;
            }
            {
                uint32_t tmp_uval = ((uint32_t)read_buffer[4] << 4U) + ((uint32_t)read_buffer[3] << 12U) + (((uint32_t)read_buffer[5] >> 4U) & 0x0FU);
                drv_state->calib_coeffs.C00 = (int32_t)tmp_uval;
            }
            {
                uint32_t tmp_uval = (((uint32_t)read_buffer[5] & 0x0FU) << 16U) + (uint32_t)read_buffer[7] + ((uint32_t)read_buffer[6] << 8U);
                drv_state->calib_coeffs.C10 = (int32_t)tmp_uval;
            }
            {
                uint32_t tmp_uval = (uint32_t)read_buffer[9] + ((uint32_t)read_buffer[8] << 8U);
                drv_state->calib_coeffs.C01 = (int16_t)(int32_t)tmp_uval;
            }
            {
                uint32_t tmp_uval = (uint32_t)read_buffer[11] + ((uint32_t)read_buffer[10] << 8U);
                drv_state->calib_coeffs.C11 = (int16_t)(int32_t)tmp_uval;
            }
            {
                uint32_t tmp_uval = (uint32_t)read_buffer[13] + ((uint32_t)read_buffer[12] << 8U);
                drv_state->calib_coeffs.C20 = (int16_t)(int32_t)tmp_uval;
            }
            {
                uint32_t tmp_uval = (uint32_t)read_buffer[15] + ((uint32_t)read_buffer[14] << 8U);
                drv_state->calib_coeffs.C21 = (int16_t)(int32_t)tmp_uval;
            }
            {
                uint32_t tmp_uval = (uint32_t)read_buffer[17] + ((uint32_t)read_buffer[16] << 8U);
                drv_state->calib_coeffs.C30 = (int16_t)(int32_t)tmp_uval;
            }

            if (drv_state->calib_coeffs.C0 > (int16_t)POW_2_11_MINUS_1)
            {
                {
                    int32_t tmp_val = (int32_t)drv_state->calib_coeffs.C0 - (int32_t)POW_2_12;
                    drv_state->calib_coeffs.C0 = (int16_t)tmp_val;
                }
            }

            if (drv_state->calib_coeffs.C1 > (int16_t)POW_2_11_MINUS_1)
            {
                {
                    int32_t tmp_val = (int32_t)drv_state->calib_coeffs.C1 - (int32_t)POW_2_12;
                    drv_state->calib_coeffs.C1 = (int16_t)tmp_val;
                }
            }

            if (drv_state->calib_coeffs.C00 > (int32_t)POW_2_19_MINUS_1)
            {
                drv_state->calib_coeffs.C00 = drv_state->calib_coeffs.C00 - (int32_t)POW_2_20;
            }

            if (drv_state->calib_coeffs.C10 > (int32_t)POW_2_19_MINUS_1)
            {
                drv_state->calib_coeffs.C10 = drv_state->calib_coeffs.C10 - (int32_t)POW_2_20;
            }

            if (drv_state->calib_coeffs.C01 > (int16_t)POW_2_15_MINUS_1)
            {
                {
                    int32_t tmp_val = (int32_t)drv_state->calib_coeffs.C01 - (int32_t)POW_2_16;
                    drv_state->calib_coeffs.C01 = (int16_t)tmp_val;
                }
            }

            if (drv_state->calib_coeffs.C11 > (int16_t)POW_2_15_MINUS_1)
            {
                {
                    int32_t tmp_val = (int32_t)drv_state->calib_coeffs.C11 - (int32_t)POW_2_16;
                    drv_state->calib_coeffs.C11 = (int16_t)tmp_val;
                }
            }

            if (drv_state->calib_coeffs.C20 > (int16_t)POW_2_15_MINUS_1)
            {
                {
                    int32_t tmp_val = (int32_t)drv_state->calib_coeffs.C20 - (int32_t)POW_2_16;
                    drv_state->calib_coeffs.C20 = (int16_t)tmp_val;
                }
            }

            if (drv_state->calib_coeffs.C21 > (int16_t)POW_2_15_MINUS_1)
            {
                {
                    int32_t tmp_val = (int32_t)drv_state->calib_coeffs.C21 - (int32_t)POW_2_16;
                    drv_state->calib_coeffs.C21 = (int16_t)tmp_val;
                }
            }

            if (drv_state->calib_coeffs.C30 > (int16_t)POW_2_15_MINUS_1)
            {
                {
                    int32_t tmp_val = (int32_t)drv_state->calib_coeffs.C30 - (int32_t)POW_2_16;
                    drv_state->calib_coeffs.C30 = (int16_t)tmp_val;
                }
            }

            /* Determine temperature source */
            // cppcheck-suppress misra-c2012-17.3
            int32_t tmp_ret_val = (int32_t)hal_i2c_read_from_addr(drv_state->dev, IFX_DPS280_TMP_COEF_SRCE_REG_ADDR, read_buffer, 1U);
            if (tmp_ret_val < 0)
            {
                ret = -1;
            }
            else if ((((uint32_t)read_buffer[0] >> 7U) & 1U) != 0U)
            {
                drv_state->tmp_ext = TMP_EXT_MEMS;
            }
            else
            {
                drv_state->tmp_ext = TMP_EXT_ASIC;
            }
        }
    }

    return (int)ret;
}

/**
 * @brief  恢复 DPS280 到后台连续测量模式（压力+温度）
 * @param[in,out] drv_state  驱动状态指针
 * @retval 0  成功
 * @retval -1 参数无效或 I2C 写入失败
 */
static int dps280_resume(struct dps280_state *drv_state)
{
    int32_t ret;
    uint8_t reg_val = 0U;

    if (drv_state == NULL)
    {
        ret = -1;
    }
    else
    {
        reg_val = DPS280_MODE_BACKGROUND_ALL;
        ret = (int32_t)hal_i2c_write_to_addr(drv_state->dev, IFX_DPS280_MEAS_CFG_REG_ADDR, &reg_val, 1U);

        if (ret >= 0)
        {
            drv_state->dev_mode = DPS280_MODE_BACKGROUND_ALL;
        }
    }

    return (int)ret;
}

/**
 * @brief  将 DPS280 切换到空闲（待机）模式
 * @param[in,out] drv_state  驱动状态指针
 * @retval 0  成功
 * @retval -1 参数无效或 I2C 写入失败
 */
// cppcheck-suppress misra-c2012-8.7
int dps280_standby(struct dps280_state *drv_state)
{
    int32_t ret;
    uint8_t reg_val = 0U;

    if (drv_state == NULL)
    {
        ret = -1;
    }
    else
    {
        reg_val = DPS280_MODE_IDLE;
        ret = (int32_t)hal_i2c_write_to_addr(drv_state->dev, IFX_DPS280_MEAS_CFG_REG_ADDR, &reg_val, 1U);

        if (ret >= 0)
        {
            drv_state->dev_mode = DPS280_MODE_IDLE;
        }
    }

    return (int)ret;
}

/**
 * @brief  配置 DPS280 的过采样率、测量速率和温度源
 * @param[in,out] drv_state  驱动状态指针
 * @param[in]     osr_temp   温度过采样率
 * @param[in]     mr_temp    温度测量速率
 * @param[in]     osr_press  压力过采样率
 * @param[in]     mr_press   压力测量速率
 * @param[in]     temp_src   温度传感器源选择
 * @retval 0  成功
 * @retval -1 参数无效或 I2C 写入失败
 */
int dps280_config(struct dps280_state *drv_state,
                  dps280_osr_e osr_temp,
                  dps280_tmp_rate_e mr_temp,
                  dps280_osr_e osr_press,
                  dps280_pm_rate_e mr_press,
                  dps280_temperature_src_e temp_src)
{
    uint8_t config;
    int32_t ret;

    if (drv_state == NULL)
    {
        ret = -1;
    }
    else
    {
        ret = 0;

        config = (uint8_t)temp_src;
        config |= (uint8_t)mr_temp;
        config |= (uint8_t)osr_temp;

        // cppcheck-suppress misra-c2012-17.3
        int32_t tmp_wr = (int32_t)hal_i2c_write_to_addr(drv_state->dev, IFX_DPS280_TMP_CFG_REG_ADDR, &config, 1U);
        if (tmp_wr < 0)
        {
            ret = -1;
        }

        if (ret == 0)
        {
            config = (uint8_t)((uint8_t)mr_press);
            config |= (uint8_t)osr_press;
            dps280_delay_us(2000U);

            // cppcheck-suppress misra-c2012-17.3
            tmp_wr = (int32_t)hal_i2c_write_to_addr(drv_state->dev, IFX_DPS280_PRS_CFG_REG_ADDR, &config, 1U);
            if (tmp_wr < 0)
            {
                ret = -1;
            }
        }

        if (ret == 0)
        {
            config = drv_state->cfg_word;

            if ((uint8_t)osr_temp > (uint8_t)OSR_8)
            {
                config |= (uint8_t)IFX_DPS280_CFG_TMP_SHIFT_EN_SET_VAL;
            }

            if ((uint8_t)osr_press > (uint8_t)OSR_8)
            {
                config |= (uint8_t)IFX_DPS280_CFG_PRS_SHIFT_EN_SET_VAL;
            }

            dps280_delay_us(2000U);

            // cppcheck-suppress misra-c2012-17.3
            tmp_wr = (int32_t)hal_i2c_write_to_addr(drv_state->dev, IFX_DPS280_CFG_REG_ADDR, &config, 1U);
            if (tmp_wr < 0)
            {
                ret = -1;
            }
        }

        if (ret == 0)
        {
            dps280_delay_us(2000U);
            drv_state->tmp_osr_scale_coeff = dps280_get_scaling_coef(osr_temp);
            drv_state->prs_osr_scale_coeff = dps280_get_scaling_coef(osr_press);
            drv_state->press_mr = mr_press;
            drv_state->temp_mr  = mr_temp;
            drv_state->temp_osr = osr_temp;
            drv_state->press_osr = osr_press;
            drv_state->tmp_ext  = temp_src;
        }
    }

    return (int)ret;
}

/**
 * @brief  DPS280 传感器初始化：检测 ID、读取校准系数、配置寄存器
 * @param[in]     dev        HAL 设备指针
 * @param[in,out] drv_state  驱动状态指针
 * @retval 0  成功
 * @retval -1 初始化失败（ID 不匹配、I2C 通信失败等）
 */
int dps280_sensor_init(struct hal_dev_s *dev, struct dps280_state *drv_state)
{
    int i;
    int32_t ret;
    uint8_t read_value;
    uint8_t config;
    bool found_signal = false;

    if (drv_state == NULL)
    {
        ret = -1;
    }
    else if (dev == NULL)
    {
        ret = -1;
    }
    else
    {
        drv_state->dev = dev;
        drv_state->cfg_word = 0U;
        drv_state->enable = false;
        ret = 0;

        // cppcheck-suppress misra-c2012-17.3
        int32_t tmp_rd = (int32_t)hal_i2c_read_from_addr(drv_state->dev, IFX_DPS280_PROD_REV_ID_REG_ADDR, &read_value, 1U);
        if (tmp_rd < 0)
        {
            ret = -1;
        }

        if (ret == 0)
        {
            if (read_value != IFX_DSPS280_PROD_REV_ID_VAL)
            {
                ret = -1;
            }
        }

        if (ret == 0)
        {
            dps280_delay_us(60000U);

            for (i = 0; (i < 50) && (found_signal == false); i++)
            {
                dps280_delay_us(20000U);

                // cppcheck-suppress misra-c2012-17.3
                tmp_rd = (int32_t)hal_i2c_read_from_addr(drv_state->dev, IFX_DPS280_MEAS_CFG_REG_ADDR, &read_value, 1U);
                if (tmp_rd < 0)
                {
                    ret = -1;
                    found_signal = true;
                }

                if ((read_value & 0xC0U) != 0U)
                {
                    found_signal = true;
                }
            }

            if (ret < 0)
            {
                /* read failed, nothing to do */
            }
        }

        if (ret == 0)
        {
            if ((read_value & 0xC0U) == 0U)
            {
                (void)printf("\n\nsig check failed,Reg(0x%x):0x%x\n\n\n", IFX_DPS280_MEAS_CFG_REG_ADDR, read_value);
                ret = -1;
            }
        }

        if (ret == 0)
        {
            ret = dps280_read_calib_coeffs(drv_state);
        }

        if (ret == 0)
        {
            dps280_delay_us(20000U);

            config = 0xA5U;
            (void)hal_i2c_write_to_addr(drv_state->dev, 0x0EU, &config, 1U);
            dps280_delay_us(2000U);

            config = 0x96U;
            (void)hal_i2c_write_to_addr(drv_state->dev, 0x0FU, &config, 1U);
            dps280_delay_us(2000U);

            config = 0x02U;
            (void)hal_i2c_write_to_addr(drv_state->dev, 0x62U, &config, 1U);
            dps280_delay_us(2000U);

            config = 0x00U;
            (void)hal_i2c_write_to_addr(drv_state->dev, 0x0EU, &config, 1U);
            dps280_delay_us(2000U);

            config = 0x00U;
            (void)hal_i2c_write_to_addr(drv_state->dev, 0x0FU, &config, 1U);

            ret = dps280_config(drv_state,
                                IFX_DPS280_TEMPERATURE_OSR,
                                IFX_DPS280_TEMPERATURE_MR,
                                IFX_DPS280_PRESSURE_OSR,
                                IFX_DPS280_PRESSURE_MR,
                                drv_state->tmp_ext);
        }

        if (ret < 0)
        {
            (void)printf("[dps280 driver] config dps280 failed\n");
        }
        else
        {
            (void)hal_i2c_read_from_addr(drv_state->dev, IFX_DPS280_TMP_CFG_REG_ADDR, &read_value, 1U);
            ret = dps280_resume(drv_state);

            if (ret == 0)
            {
                (void)printf("[dps280 driver] config dps280 successful\n");
            }
        }
    }

    return (int)ret;
}

/**
 * @brief  将 DPS280 原始压力/温度数据转换为物理值
 * @param[in]  rp        原始数据报告指针
 * @param[in]  state     驱动状态（含校准系数和缩放系数）
 * @param[out] pressure  转换后的压力值 (hPa)
 * @param[out] temp      转换后的温度值 (degC)
 *
 * @note 使用补偿公式：
 *       温度 = C0/2 + C1*T_scaled
 *       压力 = C00 + P_scaled*(C10 + P_scaled*(C20 + P_scaled*C30))
 *              + T_scaled*C01 + T_scaled*P_scaled*(C11 + P_scaled*C21)
 */
static void dps280_convert(struct dps280_report_s *rp, struct dps280_state *state, float *pressure, float *temp)
{
    double press_raw;
    double temp_raw;
    double temp_scaled;
    double temp_final;
    double press_scaled;
    double press_final;

    press_raw = (double)(uint32_t)rp->pressure[2]
              + (double)(uint32_t)rp->pressure[1] * 256.0
              + (double)(uint32_t)rp->pressure[0] * 65536.0;
    temp_raw  = (double)(uint32_t)rp->temperature[2]
              + (double)(uint32_t)rp->temperature[1] * 256.0
              + (double)(uint32_t)rp->temperature[0] * 65536.0;

    if (temp_raw > (double)POW_2_23_MINUS_1)
    {
        temp_raw = temp_raw - (double)POW_2_24;
    }

    if (press_raw > (double)POW_2_23_MINUS_1)
    {
        press_raw = press_raw - (double)POW_2_24;
    }

    temp_scaled = temp_raw / (double)(state->tmp_osr_scale_coeff);
    temp_final  = ((double)state->calib_coeffs.C0 / 2.0) + (double)state->calib_coeffs.C1 * temp_scaled;

    press_scaled = press_raw / (double)state->prs_osr_scale_coeff;

    press_final = (double)state->calib_coeffs.C00
                + press_scaled * ((double)state->calib_coeffs.C10 + press_scaled * ((double)state->calib_coeffs.C20 + press_scaled * (double)state->calib_coeffs.C30))
                + temp_scaled * (double)state->calib_coeffs.C01
                + temp_scaled * press_scaled * ((double)state->calib_coeffs.C11 + press_scaled * (double)state->calib_coeffs.C21);

    press_final = press_final * 0.01;

    *temp     = (float)temp_final;
    *pressure = (float)press_final;
}

/**
 * @brief  DPS280 HAL 初始化接口（包装 dps280_sensor_init）
 * @param[in] dev  HAL 设备指针，用于获取 user_data 中的驱动状态
 * @retval 0  成功
 * @retval -1 初始化失败
 */
int dps280_init(struct hal_dev_s *dev)
{
    int ret;

    // cppcheck-suppress misra-c2012-11.5
    struct hal_i2c_dev_s *client = (struct hal_i2c_dev_s *)dev;
    // cppcheck-suppress misra-c2012-11.5
    struct dps280_state *state = (struct dps280_state *)client->user_data;

    if (dps280_sensor_init(dev, state) == 0)
    {
        ret = 0;
    }
    else
    {
        ret = -1;
    }

    return ret;
}

/**
 * @brief  打开 DPS280 设备，验证产品版本 ID
 * @param[in] dev    HAL 设备指针
 * @param[in] oflag  打开标志（未使用）
 * @retval 0  成功
 * @retval -1  ID 读取失败或版本不匹配
 */
int dps280_open(struct hal_dev_s *dev, uint16_t oflag)
{
    int ret;
    uint8_t read_value;

    (void)oflag;

    // cppcheck-suppress misra-c2012-17.3
    int32_t tmp_rd = (int32_t)hal_i2c_read_from_addr(dev, IFX_DPS280_PROD_REV_ID_REG_ADDR, &read_value, 1U);
    if (tmp_rd < 0)
    {
        ret = -1;
    }
    else if (read_value != IFX_DSPS280_PROD_REV_ID_VAL)
    {
        ret = -1;
    }
    else
    {
        ret = 0;
    }

    return ret;
}

/**
 * @brief  关闭 DPS280 设备
 * @param[in] dev  HAL 设备指针（未使用）
 * @retval 0  总是成功
 */
int dps280_close(struct hal_dev_s *dev)
{
    (void)dev;
    return 0;
}

/**
 * @brief  从 DPS280 读取压力/温度数据并转换为物理值
 * @param[in]  dev    HAL 设备指针
 * @param[out] buffer 输出缓冲区（存放 baro_report_s 结构体）
 * @param[in]  size   缓冲区大小（未使用）
 * @param[in]  pos    读取位置（未使用）
 * @return  I2C 读取的字节数，失败返回负数
 */
int dps280_read(struct hal_dev_s *dev, void *buffer, int size, int pos)
{
    (void)size;
    (void)pos;

    // cppcheck-suppress misra-c2012-11.5
    struct hal_i2c_dev_s *client = (struct hal_i2c_dev_s *)dev;
    // cppcheck-suppress misra-c2012-11.5
    struct dps280_state *state = (struct dps280_state *)client->user_data;
    struct dps280_report_s data;
    struct baro_report_s report;
    uint8_t read_buffer[IFX_DPS280_PSR_TMP_READ_LEN] = {0U};
    int ret;

    ret = (int)hal_i2c_read_from_addr(dev, IFX_DPS280_PSR_TMP_READ_REG_ADDR, read_buffer, IFX_DPS280_PSR_TMP_READ_LEN);

    (void)memcpy(data.pressure, &(read_buffer[0]), 3U);
    (void)memcpy(data.temperature, &(read_buffer[3]), 3U);

    dps280_convert(&data, state, &report.pressure, &report.temperature);

    /* Copy back to caller buffer without void* cast */
    (void)memcpy(buffer, &report, sizeof(report));

    return ret;
}

/** @brief DPS280 驱动静态实例 */
// cppcheck-suppress misra-c2012-8.9
static struct dps280_state state_0;
/** @brief DPS280 I2C 设备静态实例 */
// cppcheck-suppress misra-c2012-8.9
static struct hal_i2c_dev_s dps280_0;

/**
 * @brief  注册 DPS280 I2C 设备到 HAL 框架
 * @retval 0  总是成功
 * @note   配置 I2C 地址 0x77，速率 1.2MHz
 */
// cppcheck-suppress misra-c2012-8.7
int dps280_register(void)
{
    dps280_0.port       = 0;
    dps280_0.address    = 0x77;
    dps280_0.cfg.flags  = HAL_I2C_WR | HAL_I2C_RD;
    dps280_0.cfg.speed  = 1200000;
    dps280_0.cfg.width  = 8;
    dps280_0.user_data  = &state_0;

    dps280_0.dev.init   = dps280_init;
    dps280_0.dev.open   = dps280_open;
    dps280_0.dev.close  = dps280_close;
    dps280_0.dev.read   = dps280_read;
    dps280_0.dev.write  = NULL;
    dps280_0.dev.ioctl  = NULL;

    (void)hal_i2c_device_register(&dps280_0, "dps280-0", HAL_O_RDWR | HAL_DEV_STANDALONE);

    return 0;
}
