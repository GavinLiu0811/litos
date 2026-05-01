/**
 * @file    mmc5883.c
 * @brief   MMC5883MA 三轴磁力计传感器 Linux 内核驱动
 * @author  litos Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - v1.0: 初始版本
 *
 * @details MMC5883MA 是 MEMSIC 出品的三轴磁力计传感器，
 *          通过 I2C 接口通信。本驱动提供设备初始化、
 *          OTP 参数读取、三轴磁场测量和 SET/RESET 功能。
 */

#include <linux/i2c/uav_sensor.h>
#include <linux/i2c.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <asm/uaccess.h>

/* Forward declarations for kernel functions not visible to cppcheck */
static inline int i2c_smbus_write_byte_data(struct i2c_client *client, uint8_t reg, uint8_t val);
static inline int i2c_smbus_read_i2c_block_data(struct i2c_client *client, uint8_t reg, uint8_t len, uint8_t *vals);

/** @brief 设备名称 */
#define SENSOR_NAME "mmc5883"
/** @brief I2C 从设备地址 */
#define SENSOR_I2C_SLAVE_ADDRESS    SENSOR_MMC5883_ADDR

/**
 * @name Register Addresses
 * @{
 */
enum {
    MMC5883MA_CHIP_ID_VAL       = 0x0CU, /**< 芯片 ID 值 */
    MMC5883MA_REG_DATA          = 0x00U, /**< 测量数据寄存器（起始） */
    MMC5883MA_REG_TEMP          = 0x06U, /**< 温度数据寄存器 */
    MMC5883MA_REG_STATUS        = 0x07U, /**< 状态寄存器 */
    MMC5883MA_REG_CTRL0         = 0x08U, /**< 控制寄存器 0 */
    MMC5883MA_REG_CTRL1         = 0x09U, /**< 控制寄存器 1 */
    MMC5883MA_REG_CTRL2         = 0x0AU, /**< 控制寄存器 2 */
    MMC5883MA_REG_SELFTEST      = 0x0EU, /**< 自检寄存器 */
    MMC5883MA_REG_PASSWORD      = 0x0FU, /**< 密码寄存器（OTP 访问用） */
    MMC5883MA_REG_OTPMODE       = 0x12U, /**< OTP 模式寄存器 */
    MMC5883MA_REG_TESTMODE      = 0x13U, /**< 测试模式寄存器 */
    MMC5883MA_REG_OTP           = 0x2AU, /**< OTP 数据寄存器 */
    MMC5883MA_REG_PRODUCTID     = 0x2FU, /**< 产品 ID 寄存器 */
};
/** @} */

/** @name Control Commands */
/** @{ */
enum {
    MMC5883MA_CMD_REFILL    = 0x20U, /**< Refill 命令 */
    MMC5883MA_CMD_RESET     = 0x10U, /**< Reset 命令 */
    MMC5883MA_CMD_SET       = 0x08U, /**< Set 命令 */
    MMC5883MA_CMD_TM_M      = 0x01U, /**< 触发磁场测量 */
    MMC5883MA_CMD_TM_T      = 0x02U, /**< 触发温度测量 */
    MMC5883MA_CMD_PASSWORD  = 0xE1U, /**< OTP 访问密码 */
    MMC5883MA_CMD_OTP_OPER  = 0x11U, /**< OTP 操作模式 */
    MMC5883MA_CMD_OTP_MR    = 0x80U, /**< OTP 读取模式 */
    MMC5883MA_CMD_OTP_ACT   = 0x80U, /**< OTP 激活 */
};
/** @} */

/** @name Measurement Rate */
/** @{ */
enum {
    MMC5883MA_CMD_100HZ = 0x00U, /**< 100 Hz 采样率 */
    MMC5883MA_CMD_200HZ = 0x01U, /**< 200 Hz 采样率 */
    MMC5883MA_CMD_400HZ = 0x02U, /**< 400 Hz 采样率 */
    MMC5883MA_CMD_600HZ = 0x03U, /**< 600 Hz 采样率 */
};
/** @} */

/** @name Measurement Constants */
/** @{ */
enum {
    MMC5883MA_OFFSET     = 32768U, /**< 16-bit 模式零场输出值 */
    MMC5883MA_SENSITIVITY = 4096U, /**< 灵敏度 (count/Gauss) */
    MMC5883MA_T_OFFSET   = 128U,   /**< 温度偏移 */
    MMC5883MA_READ_RATE  = 100U,   /**< 读取速率 */
};
/** @} */

/**
 * @struct  mmc5883_report_s
 * @brief   MMC5883MA 测量报告结构体
 */
struct mmc5883_report_s {
    int16_t x;          /**< X 轴磁场原始值 */
    int16_t y;          /**< Y 轴磁场原始值 */
    int16_t z;          /**< Z 轴磁场原始值 */
    uint8_t otp_reg[2]; /**< OTP 校准参数 */
};

static uint8_t OtpMatrix_Reg[2];
static uint16_t set_timer = 0U;

static struct i2c_client *mmc5883_i2c_client = NULL;

static const unsigned short normal_i2c[2] = {SENSOR_I2C_SLAVE_ADDRESS, I2C_CLIENT_END};

static dev_t devno;
static struct cdev *cdev;
static struct device *device;
static struct class *cls;

/**
 * @brief  测试 MMC5883MA I2C 通信，读取产品 ID
 * @param[in] client  I2C 客户端
 * @retval 0  成功
 * @retval -1 I2C 读取失败或 ID 不匹配
 */
static int mmc5883_i2c_test(struct i2c_client *client)
{
    unsigned char id;
    int ret;

    ret = i2c_smbus_read_i2c_block_data(client, (uint8_t)MMC5883MA_REG_PRODUCTID, 1, &id);
    if (ret < 0) {
        ret = -1;
    } else if (id != (unsigned char)MMC5883MA_CHIP_ID_VAL) {
        ret = -1;
    } else {
        ret = 0;
    }

    return ret;
}

/**
 * @brief  MMC5883MA I2C 设备探测回调
 * @param[in] client  I2C 客户端
 * @param[out] info   I2C 板信息
 * @retval 0  总是成功
 */
static int mmc5883_detect(struct i2c_client *client, struct i2c_board_info *info)
{
    pr_info("%s: addr=0x%x\n", __func__, client->addr);
    strlcpy(info->type, SENSOR_NAME, I2C_NAME_SIZE);

    return 0;
}

/**
 * @brief  获取 MMC5883MA 出厂补偿参数（OTP 矩阵）
 * @param[in] client  I2C 客户端
 * @retval 1  成功
 * @retval 0  OTP 读取失败
 *
 * @note 读取 OTP 寄存器 0x2A~0x2B 获得校准参数
 */
static int MEMSIC_Comp_Matrix(struct i2c_client *client)
{
    int result = 1;

    /* write the password and set the otp register read mode */
    (void)i2c_smbus_write_byte_data(client, (uint8_t)MMC5883MA_REG_PASSWORD, (uint8_t)MMC5883MA_CMD_PASSWORD);
    (void)i2c_smbus_write_byte_data(client, (uint8_t)MMC5883MA_REG_OTPMODE, (uint8_t)MMC5883MA_CMD_OTP_OPER);
    (void)i2c_smbus_write_byte_data(client, (uint8_t)MMC5883MA_REG_TESTMODE, (uint8_t)MMC5883MA_CMD_OTP_MR);
    (void)i2c_smbus_write_byte_data(client, (uint8_t)MMC5883MA_REG_CTRL2, (uint8_t)MMC5883MA_CMD_OTP_ACT);

    /* read 2 bytes data from MMC5883MA sensor registers 0x2A~0x2B */
    if (i2c_smbus_read_i2c_block_data(client, (uint8_t)MMC5883MA_REG_OTP, 2, OtpMatrix_Reg) < 0) {
        result = 0;
    }

    return result;
}

/**
 * @brief  MMC5883MA 客户端初始化：SET 命令、设置速率、验证 ID
 * @param[in] client  I2C 客户端
 * @retval 0  成功
 * @retval -1 初始化失败
 */
static int mmc5883_init_client(struct i2c_client *client)
{
    uint8_t data = 0U;
    int ret;

    (void)i2c_smbus_write_byte_data(client, (uint8_t)MMC5883MA_REG_CTRL0, (uint8_t)MMC5883MA_CMD_SET);
    mdelay(2U);
    (void)i2c_smbus_write_byte_data(client, (uint8_t)MMC5883MA_REG_CTRL1, (uint8_t)MMC5883MA_CMD_100HZ);
    mdelay(2U);
    (void)i2c_smbus_write_byte_data(client, (uint8_t)MMC5883MA_REG_CTRL0, (uint8_t)MMC5883MA_CMD_TM_M);
    mdelay(10U);

    ret = i2c_smbus_read_i2c_block_data(client, (uint8_t)MMC5883MA_REG_PRODUCTID, 1, &data);

    if (ret < 0) {
        printk("%s can not read client\n", __func__);
        ret = -1;
    } else if (data != (uint8_t)MMC5883MA_CHIP_ID_VAL) {
        printk("%s unvalid id:%d\n", __func__, (int)data);
        ret = -1;
    } else {
        printk("==%s==\r\n", __func__);
        (void)MEMSIC_Comp_Matrix(client);
        ret = 0;
    }

    return ret;
}

/**
 * @brief  执行 MMC5883MA 三轴磁场测量
 * @param[in]  client  I2C 客户端
 * @param[out] pf      测量报告结构体
 * @retval >=0 成功（I2C 读取字节数）
 * @retval -1  读取失败
 *
 * @note 每 3 次测量执行一次 SET 命令以恢复传感器灵敏度
 */
static int mmc5883_measure(struct i2c_client *client, struct mmc5883_report_s *pf)
{
    char buf[7];
    int32_t i;
    uint16_t data_temp[3] = {0U};
    int set_ret;
    int ret;

    ret = i2c_smbus_read_i2c_block_data(client, (uint8_t)MMC5883MA_REG_DATA, 7, buf);
    if (ret >= 0) {
        /* the output raw data unit is "count or LSB" */
        for (i = 0; i < 3; i++) {
            data_temp[i] = (uint16_t)((uint16_t)(uint8_t)buf[(2U * (uint32_t)i) + 1U] << 8U | (uint8_t)buf[2U * (uint32_t)i]);
        }

        pf->x = (int16_t)(data_temp[0] - MMC5883MA_OFFSET);
        pf->y = (int16_t)(data_temp[1] - MMC5883MA_OFFSET);
        pf->z = (int16_t)(data_temp[2] - MMC5883MA_OFFSET);
        pf->otp_reg[0] = OtpMatrix_Reg[0];
        pf->otp_reg[1] = OtpMatrix_Reg[1];
    } else {
        printk("MMC5883MA_REG_DATA failed \r\n");
        ret = -1;
    }

    if (ret >= 0) {
        set_ret = i2c_smbus_write_byte_data(client, (uint8_t)MMC5883MA_REG_CTRL0, (uint8_t)MMC5883MA_CMD_TM_M);
        if (set_ret < 0) {
            printk("MMC5883MA_REG_CTRL0 failed \r\n");
        }

        set_timer++;
        if (set_timer > MMC5883MA_READ_RATE * 3U) {
            set_timer = 0U;
            set_ret = i2c_smbus_write_byte_data(client, (uint8_t)MMC5883MA_REG_CTRL0, (uint8_t)MMC5883MA_CMD_SET);
            if (set_ret < 0) {
                printk("MMC5883MA_REG_CTRL0 failed \r\n");
            }
        }
    }

    return ret;
}

/**
 * @brief  MMC5883MA 字符设备 open 操作
 * @param[in] inode  inode 指针
 * @param[in] filp   file 指针
 * @retval 0  成功
 * @retval -1 设备未找到或初始化失败
 */
static int mmc5883_open(struct inode *inode, struct file *filp)
{
    int ret;

    (void)inode;
    (void)filp;

    if (mmc5883_i2c_test(mmc5883_i2c_client) < 0) {
        ret = -1;
    } else if (mmc5883_init_client(mmc5883_i2c_client) < 0) {
        ret = -1;
    } else {
        (void)i2c_smbus_write_byte_data(mmc5883_i2c_client, (uint8_t)MMC5883MA_REG_CTRL0, (uint8_t)MMC5883MA_CMD_TM_M);
        mdelay(10U);
        ret = 0;
    }

    return ret;
}

/**
 * @brief  MMC5883MA 字符设备 release 操作
 * @param[in] inode  inode 指针
 * @param[in] filp   file 指针
 * @retval 0  总是成功
 */
static int mmc5883_release(struct inode *inode, struct file *filp)
{
    (void)inode;
    (void)filp;
    return 0;
}

/**
 * @brief  MMC5883MA 字符设备 read 操作
 * @param[in]  filp  file 指针
 * @param[out] buf   用户空间缓冲区
 * @param[in]  size  缓冲区大小
 * @param[in]  ppos  文件偏移
 * @retval 1  成功
 * @retval -1 读取失败
 */
static ssize_t mmc5883_read(struct file *filp, char __user *buf, size_t size, loff_t *ppos)
{
    struct mmc5883_report_s data;
    int ret;

    (void)filp;
    (void)size;
    (void)ppos;

    ret = mmc5883_measure(mmc5883_i2c_client, &data);
    if (ret < 0) {
        ret = -1;
    } else {
        (void)copy_to_user(buf, (void *)&data, sizeof(data));
        ret = 1;
    }

    return (ssize_t)ret;
}

static const struct file_operations mmc5883_fops = {
    .owner   = THIS_MODULE,
    .read    = mmc5883_read,
    .open    = mmc5883_open,
    .release = mmc5883_release,
};

/**
 * @brief  MMC5883MA I2C probe 回调
 * @param[in] client  I2C 客户端
 * @param[in] id      I2C 设备 ID
 * @retval 0  总是成功
 */
static int mmc5883_probe(struct i2c_client *client, const struct i2c_device_id *id)
{
    (void)id;

    if (mmc5883_i2c_client == NULL) {
        mmc5883_i2c_client = client;
    }

    if (mmc5883_i2c_client == NULL) {
        printk("==%s== failed\r\n", __func__);
    }

    return 0;
}

/**
 * @brief  MMC5883MA I2C remove 回调
 * @param[in] client  I2C 客户端
 * @retval 0  总是成功
 */
static int mmc5883_remove(struct i2c_client *client)
{
    (void)client;
    return 0;
}

static const struct i2c_device_id mmc5883_id[] = {
    { SENSOR_NAME, 1 },
    { }
};
MODULE_DEVICE_TABLE(i2c, mmc5883_id);

static struct i2c_driver mmc5883_driver = {
    .class       = I2C_CLASS_HWMON,
    .driver      = {
        .name   = SENSOR_NAME,
        .owner  = THIS_MODULE,
    },
    .probe       = mmc5883_probe,
    .remove      = mmc5883_remove,
    .id_table    = mmc5883_id,
    .detect      = mmc5883_detect,
    .address_list = normal_i2c,
};

/**
 * @brief  MMC5883MA 模块初始化入口
 * @retval 0  成功
 * @retval -ENODEV I2C 驱动注册失败
 */
static int __init mmc5883_init(void)
{
    int ret = -1;
    int result;

    ret = i2c_add_driver(&mmc5883_driver);
    if (ret < 0) {
        printk(KERN_INFO "add mmc5883 i2c driver failed\n");
        ret = -ENODEV;
    } else {
        result = alloc_chrdev_region(&devno, 0, 1, "mmc5883");
        if (result < 0) {
            ret = result;
        } else {
            cdev = cdev_alloc();
            cdev_init(cdev, &mmc5883_fops);
            cdev->owner = THIS_MODULE;
            result = cdev_add(cdev, devno, 1);

            cls = class_create(THIS_MODULE, "mmc5883");
            if (IS_ERR(cls)) {
                ret = (int)PTR_ERR(cls);
                printk("==%s== class_create failed:%d\r\n", __func__, ret);
            } else {
                device = device_create(cls, NULL, devno, NULL, "mmc5883");
                if (IS_ERR(device)) {
                    ret = (int)PTR_ERR(device);
                    printk("==%s== device_create failed:%d\r\n", __func__, ret);
                }
            }

            printk("==%s== done:%d\r\n", __func__, result);
        }
    }

    return ret;
}

/**
 * @brief  MMC5883MA 模块退出清理
 */
static void __exit mmc5883_exit(void)
{
    printk(KERN_INFO "remove mmc5883 i2c driver.\n");
    device_destroy(cls, devno);
    class_destroy(cls);
    cdev_del(cdev);
    unregister_chrdev_region(devno, 1);
    i2c_del_driver(&mmc5883_driver);
}

module_init(mmc5883_init);
module_exit(mmc5883_exit);

MODULE_DESCRIPTION("mmc5883 mag Sensor driver");
MODULE_LICENSE("GPL");
MODULE_VERSION("1.1");
