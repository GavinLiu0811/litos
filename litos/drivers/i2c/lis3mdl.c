#include <linux/i2c.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <asm/uaccess.h>

    if (!(expr)) {\
        printk(KERN_ERR "Assertion failed! %s,%d,%s,%s\n",\
                __FILE__, __LINE__, __func__, #expr);\
    }

#define SENSOR_NAME "lis3mdl"
#define SENSOR_I2C_SLAVE_ADDRESS    0x1CU

/******************************************************************************/
/***************** MAGNETIC SENSOR REGISTER ADDRESSES  ************************/
/******************************************************************************/

enum {
    LIS3MDL_M_WHO_AM_I_ADDR   = 0x0FU,
    LIS3MDL_M_WHO_AM_I_VALUE  = 0x3DU,
    LIS3MDL_M_CTRL_REG1_M     = 0x20U,
    LIS3MDL_M_CTRL_REG2_M     = 0x21U,
    LIS3MDL_M_CTRL_REG3_M     = 0x22U,
    LIS3MDL_M_OUT_X_L_M       = 0x28U,
    LIS3MDL_M_OUT_X_H_M       = 0x29U,
    LIS3MDL_M_OUT_Y_L_M       = 0x2AU,
    LIS3MDL_M_OUT_Y_H_M       = 0x2BU,
    LIS3MDL_M_OUT_Z_L_M       = 0x2CU,
    LIS3MDL_M_OUT_Z_H_M       = 0x2DU,
    LIS3MDL_M_INT_CFG         = 0x30U,
    LIS3MDL_M_INT_SRC         = 0x31U,
    LIS3MDL_M_INT_THS_L_M     = 0x32U,
    LIS3MDL_M_INT_THS_H_M     = 0x33U,
};

enum {
    LIS3MDL_M_MEMS_ADDRESS    = 0x1CU,
};

enum {
    I_AM_LIS3MDL_M            = 0x3DU,
};

/*********************************** REGISTERS VALUE ****************************************/

enum {
    LIS3MDL_M_TEMP_COMP_DISABLE       = 0x00U,
    LIS3MDL_M_TEMP_COMP_ENABLE        = 0x80U,
    LIS3MDL_M_TEMP_COMP_MASK          = 0x80U,
};

enum {
    LIS3MDL_M_OM_LP                   = 0x00U,
    LIS3MDL_M_OM_MP                   = 0x20U,
    LIS3MDL_M_OM_HP                   = 0x40U,
    LIS3MDL_M_OM_UHP                  = 0x60U,
    LIS3MDL_M_OM_MASK                 = 0x60U,
};

enum {
    LIS3MDL_M_DO_0_625                = 0x00U,
    LIS3MDL_M_DO_1_25                 = 0x04U,
    LIS3MDL_M_DO_2_5                  = 0x08U,
    LIS3MDL_M_DO_5                    = 0x0CU,
    LIS3MDL_M_DO_10                   = 0x10U,
    LIS3MDL_M_DO_20                   = 0x14U,
    LIS3MDL_M_DO_40                   = 0x18U,
    LIS3MDL_M_DO_80                   = 0x1CU,
    LIS3MDL_M_DO_MASK                 = 0x1CU,
};

enum {
    LIS3MDL_M_ST_DISABLE              = 0x00U,
    LIS3MDL_M_ST_ENABLE               = 0x01U,
    LIS3MDL_M_ST_MASK                 = 0x01U,
};

enum {
    LIS3MDL_M_FS_4                    = 0x00U,
    LIS3MDL_M_FS_8                    = 0x20U,
    LIS3MDL_M_FS_12                   = 0x40U,
    LIS3MDL_M_FS_16                   = 0x60U,
    LIS3MDL_M_FS_MASK                 = 0x60U,
};

enum {
    LIS3MDL_M_REBOOT_NORMAL           = 0x00U,
    LIS3MDL_M_REBOOT_MEM_CONTENT      = 0x08U,
    LIS3MDL_M_REBOOT_MASK             = 0x08U,
};

enum {
    LIS3MDL_M_SOFT_RST_DEFAULT        = 0x00U,
    LIS3MDL_M_SOFT_RST_RESET          = 0x04U,
    LIS3MDL_M_SOFT_RST_MASK           = 0x04U,
};

enum {
    LIS3MDL_M_I2C_ENABLE              = 0x00U,
    LIS3MDL_M_I2C_DISABLE             = 0x80U,
    LIS3MDL_M_I2C_MASK                = 0x80U,
};

enum {
    LIS3MDL_M_LP_ENABLE               = 0x00U,
    LIS3MDL_M_LP_DISABLE              = 0x20U,
    LIS3MDL_M_LP_MASK                 = 0x20U,
};

enum {
    LIS3MDL_M_SPI_R_ENABLE            = 0x00U,
    LIS3MDL_M_SPI_R_DISABLE           = 0x40U,
    LIS3MDL_M_SPI_R_MASK              = 0x40U,
};

enum {
    LIS3MDL_M_MD_CONTINUOUS           = 0x00U,
    LIS3MDL_M_MD_SINGLE               = 0x01U,
    LIS3MDL_M_MD_PD                   = 0x02U,
    LIS3MDL_M_MD_MASK                 = 0x03U,
};

static struct i2c_client *lis3mdl_i2c_client = NULL;

struct lis3mdl_report_s {
    int16_t x;
    int16_t y;
    int16_t z;
};

static const unsigned short normal_i2c[2] = {SENSOR_I2C_SLAVE_ADDRESS, I2C_CLIENT_END};

static bool lis3mdl_test(struct i2c_client *client)
{
    int retry;

    retry = i2c_smbus_read_byte_data(client, (uint8_t)LIS3MDL_M_WHO_AM_I_ADDR);
    if (retry == (int)LIS3MDL_M_WHO_AM_I_VALUE) {
        return true;
    } else {
        return false;
    }
}

static int lis3mdl_detect(struct i2c_client *client, struct i2c_board_info *info)
{
    pr_info("%s: addr=0x%x\n", __func__, client->addr);
    strlcpy(info->type, SENSOR_NAME, I2C_NAME_SIZE);
    return 0;
}

static int lis3mdl_init_client(struct i2c_client *client)
{
    int result;

    if (i2c_smbus_read_byte_data(client, (uint8_t)LIS3MDL_M_WHO_AM_I_ADDR) != (int)LIS3MDL_M_WHO_AM_I_VALUE) {
        return -1;
    }
    /* Continuous-conversion mode, 4 wire SPI */
    result = i2c_smbus_write_byte_data(client, (uint8_t)LIS3MDL_M_CTRL_REG3_M, 0x00U);
    /* Ultra-high-performance mode, temperature sensor disabled,FAST_ODR enabled (155 Hz) */
    result = i2c_smbus_write_byte_data(client, (uint8_t)LIS3MDL_M_CTRL_REG1_M, 0x62U);
    /* Full-scale configurate to 8 gauss */
    result = i2c_smbus_write_byte_data(client, (uint8_t)LIS3MDL_M_CTRL_REG2_M, 0x20U);

    (void)result;
    return 0;
}

static int lis3mdl_measure(struct lis3mdl_report_s *pf)
{
    uint8_t buff[6];

    i2c_smbus_read_i2c_block_data(lis3mdl_i2c_client, (uint8_t)LIS3MDL_M_OUT_X_L_M, 6, buff);
    pf->x = (int16_t)((int16_t)buff[1] << 8 | (int16_t)buff[0]);
    pf->y = (int16_t)((int16_t)buff[3] << 8 | (int16_t)buff[2]);
    pf->z = (int16_t)((int16_t)buff[5] << 8 | (int16_t)buff[4]);

    return 0;
}

int lis3mdl_open(struct inode *inode, struct file *filp)
{
    (void)inode;
    (void)filp;

    printk("lis3mdl_test\n");
    if (lis3mdl_test(lis3mdl_i2c_client) == false) {
        printk("device lis3mdl not found\n");
        return -1;
    }
    printk("lis3mdl_init_client\n");
    lis3mdl_init_client(lis3mdl_i2c_client);
    printk("device lis3mdl open success\n");
    return 0;
}

int lis3mdl_release(struct inode *inode, struct file *filp)
{
    (void)inode;
    (void)filp;
    printk("==%s==\r\n", __func__);
    return 0;
}

static ssize_t lis3mdl_read(struct file *filp, char __user *buf, size_t size, loff_t *ppos)
{
    struct lis3mdl_report_s data;

    (void)filp;
    (void)size;
    (void)ppos;

    lis3mdl_measure(&data);
    (void)copy_to_user(buf, (void *)&data, sizeof(data));
    return 1;
}

static const struct file_operations lis3mdl_fops = {
    .owner   = THIS_MODULE,
    .read    = lis3mdl_read,
    .open    = lis3mdl_open,
    .release = lis3mdl_release,
};

static int lis3mdl_probe(struct i2c_client *client, const struct i2c_device_id *id)
{
    (void)id;

    printk("lis3mdl_probe\n");
    if (lis3mdl_i2c_client == NULL) {
        client->max_speed = 400U * 1000U;
        lis3mdl_i2c_client = client;
    }

    if (lis3mdl_i2c_client == NULL) {
        printk("==%s== failed\r\n", __func__);
    }

    return 0;
}

static int lis3mdl_remove(struct i2c_client *client)
{
    (void)client;
    return 0;
}

static const struct i2c_device_id lis3mdl_id[] = {
    { SENSOR_NAME, 1 },
    { }
};
MODULE_DEVICE_TABLE(i2c, lis3mdl_id);

static struct i2c_driver lis3mdl_driver = {
    .class       = I2C_CLASS_HWMON,
    .driver      = {
        .name   = SENSOR_NAME,
        .owner  = THIS_MODULE,
    },
    .probe       = lis3mdl_probe,
    .remove      = lis3mdl_remove,
    .id_table    = lis3mdl_id,
    .detect      = lis3mdl_detect,
    .address_list = normal_i2c,
};

static int __init lis3mdl_init(void)
{
    int ret = -1;
    int result;
    dev_t local_devno;
    struct cdev *local_cdev;
    struct device *local_device;
    struct class *local_cls;

    ret = i2c_add_driver(&lis3mdl_driver);
    if (ret < 0) {
        printk(KERN_INFO "add lis3mdl i2c driver failed\n");
        return -ENODEV;
    }

    result = alloc_chrdev_region(&local_devno, 0, 1, "lis3mdl");
    if (result < 0)
        return result;

    local_cdev = cdev_alloc();
    cdev_init(local_cdev, &lis3mdl_fops);
    local_cdev->owner = THIS_MODULE;
    result = cdev_add(local_cdev, local_devno, 1);

    local_cls = class_create(THIS_MODULE, "lis3mdl");
    if (IS_ERR(local_cls)) {
        ret = (int)PTR_ERR(local_cls);
        printk("==%s== class_create failed:%d\r\n", __func__, ret);
    }

    local_device = device_create(local_cls, NULL, local_devno, NULL, "lis3mdl");
    if (IS_ERR(local_device)) {
        ret = (int)PTR_ERR(local_device);
        printk("==%s== device_create failed:%d\r\n", __func__, ret);
    }

    return ret;
}

static void __exit lis3mdl_exit(void)
{
    printk(KERN_INFO "remove lis3mdl i2c driver.\n");
    i2c_del_driver(&lis3mdl_driver);
}

module_init(lis3mdl_init);
module_exit(lis3mdl_exit);

MODULE_AUTHOR("Lv Yuanzhou <lvyuanzhou@allwinnertech.com.com>");
MODULE_DESCRIPTION("lis3mdl 3-Axis Orientation/Motion Detection Sensor driver");
MODULE_LICENSE("GPL");
MODULE_VERSION("1.1");
