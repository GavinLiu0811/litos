/**
 * @file    qmc5883.c
 * @brief   QMC5883L 三轴磁力计传感器 I2C 驱动
 * @author  litos Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - v1.0: 初始版本
 *
 * @details QMC5883L 是三维磁力计传感器，支持 I2C 接口。
 *          本驱动提供设备配置、三轴磁场和温度数据读取功能。
 */

#include "i2c.h"
#include <stdbool.h>
#include <stdint.h>
#include "device_types.h"
#include "litos.h"

/** @name Register Addresses */
/** @{ */
enum {
    QMC5883_I2C_ADDRESS    = 0x0DU, /**< I2C 设备地址 */
    QMC5883_DATA_X_LSB_REG = 0x00U, /**< X 轴低字节数据寄存器 */
    QMC5883_CONTROL_REG    = 0x09U, /**< 控制寄存器 */
    QMC5883_RESET_REG      = 0x0BU, /**< 复位寄存器 */
    QMC5883_ID_REG         = 0x0DU, /**< 芯片 ID 寄存器 */
    QMC5883_ID_VAL         = 0xFFU, /**< 芯片 ID 预期值 */
};
/** @} */

/* Forward declarations for functions from i2c.h and litos.h not visible to cppcheck */
int32_t lt_i2c_read_from_addr(struct lt_dev_s *dev, uint8_t reg, unsigned char *buf, uint32_t len);
int32_t lt_i2c_write_to_addr(struct lt_dev_s *dev, uint8_t reg, unsigned char *buf, uint32_t len);

/**
 * @brief  初始化 QMC5883L：读取 ID、复位、配置控制寄存器
 * @param[in] dev  LT 设备指针
 * @retval 0  成功
 * @retval -1 ID 不匹配或配置失败
 */
static int32_t qmc5883_init(struct lt_dev_s *dev)
{
    int32_t i;
    int32_t ret;
    unsigned char id;
    unsigned char reg_val;

    ret = -1;
    lt_msleep(50U);
    (void)lt_i2c_read_from_addr(dev, (uint8_t)QMC5883_ID_REG, &id, 1);
    lt_msleep(50U);
    (void)lt_i2c_read_from_addr(dev, (uint8_t)QMC5883_ID_REG, &id, 1);
    lt_msleep(50U);
    (void)lt_i2c_read_from_addr(dev, (uint8_t)QMC5883_ID_REG, &id, 1);
    (void)lsh_printf("[QMC5883]ID = 0x%02x(%d)\r\n", id, (int)id);
    if (id == (unsigned char)QMC5883_ID_VAL) {
        reg_val = 0x01U;
        (void)lt_i2c_write_to_addr(dev, (uint8_t)QMC5883_RESET_REG, &reg_val, 1);
        reg_val = 0x40U;
        (void)lt_i2c_write_to_addr(dev, 0x20U, &reg_val, 1);

        reg_val = 0x01U;
        (void)lt_i2c_write_to_addr(dev, 0x21U, &reg_val, 1);

        /* OSR=512, RNG=+/-2G, ODR=200Hz, MODE=continuous */
        reg_val = 0x0DU;
        (void)lt_i2c_write_to_addr(dev, (uint8_t)QMC5883_CONTROL_REG, &reg_val, 1);

        for (i = 0; i < 20; i++) {
            lt_msleep(5U);
            reg_val = 0U;
            (void)lt_i2c_read_from_addr(dev, (uint8_t)QMC5883_CONTROL_REG, &reg_val, 1);
            if (reg_val == 0x0DU) {
                break;
            }
        }

        if (reg_val == 0x0DU) {
            (void)lsh_printf("[QMC5883] device inited\r\n");
            ret = 0;
        }
    }

    return ret;
}

/**
 * @brief  打开 QMC5883L 设备并检查 ID
 * @param[in] dev    LT 设备指针
 * @param[in] oflag  打开标志（未使用）
 * @retval 0  ID 匹配
 * @retval -1 ID 不匹配
 */
static int32_t qmc5883_open(struct lt_dev_s *dev, uint16_t oflag)
{
    unsigned char id;
    int32_t ret;

    (void)oflag;

    (void)lt_i2c_read_from_addr(dev, (uint8_t)QMC5883_ID_REG, &id, 1);

    if (id != (unsigned char)QMC5883_ID_VAL) {
        ret = -1;
    } else {
        ret = 0;
    }

    return ret;
}

/**
 * @brief  读取 QMC5883L 三轴磁场数据
 * @param[in]  dev    LT 设备指针
 * @param[out] buffer 输出缓冲区（mag_report_s）
 * @param[in]  size   缓冲区大小
 * @param[in]  pos    读取位置（未使用）
 * @return  成功返回 size，失败返回 -1
 *
 * @note 灵敏度：0.12207 mG/LSB
 */
static int32_t qmc5883_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos)
{
    /* cppcheck-suppress misra-c2012-11.5 */
    struct mag_report_s *report = (struct mag_report_s *)buffer;
    uint8_t buf[6];
    uint16_t raw_val;
    int16_t temp;
    int32_t ret;

    (void)pos;

    if (size < (int32_t)sizeof(struct mag_report_s)) {
        ret = -1;
    } else if (lt_i2c_read_from_addr(dev, (uint8_t)QMC5883_DATA_X_LSB_REG, buf, 6) > 0) {
        raw_val = ((uint16_t)buf[1] << 8U) | (uint16_t)buf[0];
        temp = (int16_t)raw_val;
        report->data[0] = (float)temp * 0.12207f;
        raw_val = ((uint16_t)buf[3] << 8U) | (uint16_t)buf[2];
        temp = (int16_t)raw_val;
        report->data[1] = (float)temp * 0.12207f;
        raw_val = ((uint16_t)buf[5] << 8U) | (uint16_t)buf[4];
        temp = (int16_t)raw_val;
        report->data[2] = (float)temp * 0.12207f;

        ret = size;
    } else {
        ret = 0;
    }

    return ret;
}

/**
 * @brief  写 QMC5883L 设备（空操作）
 * @param[in] dev    LT 设备指针（未使用）
 * @param[in] buffer 写数据（未使用）
 * @param[in] size   数据大小
 * @param[in] pos    写位置（未使用）
 * @return  返回 size
 */
static int32_t qmc5883_write(struct lt_dev_s *dev, const void *buffer, int32_t size, int32_t pos)
{
    (void)dev;
    (void)buffer;
    (void)pos;
    return size;
}

/**
 * @brief  QMC5883L 控制接口（空操作）
 * @param[in] dev  LT 设备指针（未使用）
 * @param[in] cmd  IOCTL 命令（未使用）
 * @param[in] args 命令参数（未使用）
 * @retval 0  总是成功
 */
static int32_t qmc5883_ioctl(struct lt_dev_s *dev, uint32_t cmd, void *args)
{
    (void)dev;
    (void)cmd;
    (void)args;
    return 0;
}

/**
 * @brief  关闭 QMC5883L 设备
 * @param[in] dev  LT 设备指针（未使用）
 * @retval 0  总是成功
 * @note 可在此处休眠设备以节省功耗
 */
static int32_t qmc5883_close(struct lt_dev_s *dev)
{
    (void)dev;
    /* we can sleep mpu6050 here for saving power */
    return 0;
}

/** @brief QMC5883L I2C 设备静态实例 */
static struct lt_i2c_dev_s qmc5883;

/**
 * @brief  注册 QMC5883L I2C 设备
 * @retval 0  总是成功
 * @note   配置 I2C 地址 0x0D，速率 100kHz，端口 1
 */
/* cppcheck-suppress misra-c2012-8.4 */
int32_t qmc5883_register(void)
{
    qmc5883.port      = 1U;
    qmc5883.address   = (uint8_t)QMC5883_I2C_ADDRESS;
    { unsigned int tmp = (unsigned int)LT_I2C_WR | (unsigned int)LT_I2C_RD; qmc5883.cfg.flags = (uint8_t)tmp; }
    qmc5883.cfg.speed = 100000U;
    qmc5883.cfg.width = 8U;

    qmc5883.dev.init  = qmc5883_init;
    qmc5883.dev.open  = qmc5883_open;
    qmc5883.dev.close = qmc5883_close;
    qmc5883.dev.read  = qmc5883_read;
    qmc5883.dev.write = qmc5883_write;
    qmc5883.dev.ioctl = qmc5883_ioctl;

    return i2c_device_register(&qmc5883, "qmc5883", O_RDWR | LT_DEVICE_FLAG_STANDALONE);
}
