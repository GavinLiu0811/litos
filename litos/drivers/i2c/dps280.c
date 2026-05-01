#include "hal_i2c.h"
#include <stdbool.h>
#include <stdint.h>
#include <hal_sensor.h>

/* Attributes: Product identification and version */

static const char * const VENDOR_NAME = "Infineon";
static const char * const DRIVER_NAME = "IFXDD";
static const char * const DEVICE_NAME = "Digital Barometric Pressure Sensor";
static const char * const DEVICE_MODEL_NAME = "DPS280";
static const double DEVICE_HW_VERSION = 1.0;
static const double DRIVER_VERSION = 1.0;

/* Register addresses and bit masks */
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
};

/* _______________________________________________________ */

/* Struct to hold calibration coefficients read from device */
typedef struct {
    int16_t C0;
    int16_t C1;
    int32_t C00;
    int32_t C10;
    int16_t C01;
    int16_t C11;
    int16_t C20;
    int16_t C21;
    int16_t C30;
} dps280_cal_coeff_regs_s;

typedef enum {
    DPS280_MODE_IDLE                   = 0x00,
    DPS280_MODE_COMMAND_PRESSURE       = 0x01,
    DPS280_MODE_COMMAND_TEMPERATURE    = 0x02,
    DPS280_MODE_BACKGROUND_PRESSURE    = 0x04,
    DPS280_MODE_BACKGROUND_TEMPERATURE = 0x08,
    DPS280_MODE_BACKGROUND_ALL         = 0x10,
} dps280_operating_modes_e;

typedef enum {
    OSR_SF_1   = 524288,
    OSR_SF_2   = 1572864,
    OSR_SF_4   = 3670016,
    OSR_SF_8   = 7864320,
    OSR_SF_16  = 253952,
    OSR_SF_32  = 516096,
    OSR_SF_64  = 1040384,
    OSR_SF_128 = 2088960,
} dps280_scaling_coeffs_e;

typedef enum {
    OSR_1   = 0x00,
    OSR_2   = 0x01,
    OSR_4   = 0x02,
    OSR_8   = 0x04,
    OSR_16  = 0x08,
    OSR_32  = 0x10,
    OSR_64  = 0x20,
    OSR_128 = 0x40,
} dps280_osr_e;

typedef enum {
    PM_MR_1   = 0x00,
    PM_MR_2   = 0x01,
    PM_MR_4   = 0x02,
    PM_MR_8   = 0x04,
    PM_MR_16  = 0x08,
    PM_MR_32  = 0x10,
    PM_MR_64  = 0x20,
    PM_MR_128 = 0x40,
} dps280_pm_rate_e;

typedef enum {
    TMP_MR_1   = 0x00,
    TMP_MR_2   = 0x01,
    TMP_MR_4   = 0x02,
    TMP_MR_8   = 0x04,
    TMP_MR_16  = 0x08,
    TMP_MR_32  = 0x10,
    TMP_MR_64  = 0x20,
    TMP_MR_128 = 0x40,
} dps280_tmp_rate_e;

typedef enum {
    TMP_EXT_ASIC = 0x00,
    TMP_EXT_MEMS = 0x80,
} dps280_temperature_src_e;

/* Meaningful Default Configuration */
#define IFX_DPS280_TEMPERATURE_OSR OSR_16
#define IFX_DPS280_PRESSURE_OSR    OSR_16
#define IFX_DPS280_TEMPERATURE_MR  TMP_MR_16
#define IFX_DPS280_PRESSURE_MR     PM_MR_16

struct dps280_state {
    dps280_scaling_coeffs_e  tmp_osr_scale_coeff;
    dps280_scaling_coeffs_e  prs_osr_scale_coeff;
    dps280_cal_coeff_regs_s  calib_coeffs;
    dps280_operating_modes_e dev_mode;
    dps280_pm_rate_e         press_mr;
    dps280_tmp_rate_e        temp_mr;
    dps280_osr_e             temp_osr;
    dps280_osr_e             press_osr;
    dps280_temperature_src_e tmp_ext;
    uint8_t                  cfg_word;
    bool                     enable;
    struct hal_dev_s        *dev;
};

struct dps280_report_s {
    uint8_t pressure[3];
    uint8_t temperature[3];
};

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

int dps280_close(struct hal_dev_s *dev)
{
    (void)dev;
    return 0;
}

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

// cppcheck-suppress misra-c2012-8.9
static struct dps280_state state_0;
// cppcheck-suppress misra-c2012-8.9
static struct hal_i2c_dev_s dps280_0;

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
