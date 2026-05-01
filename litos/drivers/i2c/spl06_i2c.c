#include <linux/i2c.h>
#include <linux/i2c/uav_sensor.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <asm/uaccess.h>
#include <linux/types.h>
#include <linux/string.h>

#define SENSOR_NAME "spl06"
#define SENSOR_I2C_SLAVE_ADDRESS 0x76U
#define SENSOR_I2C_SPEED        (1200U * 1000U)

static struct i2c_client *spl06_i2c_client = NULL;

enum {
    CONTINUOUS_PRESSURE    = 1U,
    CONTINUOUS_TEMPERATURE = 2U,
    CONTINUOUS_P_AND_T     = 3U,
    PRESSURE_SENSOR     = 0U,
    TEMPERATURE_SENSOR  = 1U,
};

enum {
    SPL06_REG_PRE      = 0x00U,
    SPL06_REG_TEMP     = 0x03U,
    SPL06_REG_PRS_CFG  = 0x06U,
    SPL06_REG_TMP_CFG  = 0x07U,
    SPL06_REG_MEAS_CFG = 0x08U,
    SPL06_REG_CFG      = 0x09U,
    SPL06_REG_RST      = 0x0CU,
    SPL06_REG_ID       = 0x0DU,
    SPL06_REG_CONF     = 0x10U,
};

typedef struct
{
    int16_t c0;
    int16_t c1;
    int32_t c00;
    int32_t c10;
    int16_t c01;
    int16_t c11;
    int16_t c20;
    int16_t c21;
    int16_t c30;
    uint8_t id;
    int32_t kP;
    int32_t kT;
} spl06_calib_data;

struct spl06_report_s {
    spl06_calib_data calib;
    int32_t rawPre;
    int32_t rawTemp;
};

static const unsigned short normal_i2c[2] = {SENSOR_I2C_SLAVE_ADDRESS, 0};

static dev_t devno;
static struct cdev *cdev;
static struct device *device;
static struct class *cls;

/* cppcheck-suppress misra-c2012-8.9 */
static spl06_calib_data spl06_calib;

/* Forward declarations */
int spl06_read8(struct i2c_client *client, uint8_t reg, uint8_t *data);
int spl06_write8(struct i2c_client *client, uint8_t reg, uint8_t val);
int spl06_readCoefficients(struct i2c_client *client);
void spl06_rateset(struct i2c_client *client, uint8_t iSensor, uint8_t u8SmplRate, uint8_t u8OverSmpl);
int spl06_open(struct inode *inode, struct file *filp);
int spl06_release(struct inode *inode, struct file *filp);
ssize_t spl06_read(struct file *filp, char __user *buf, size_t size, loff_t *ppos);

int spl06_read8(struct i2c_client *client, uint8_t reg, uint8_t *data)
{
    int ret;

    ret = i2c_smbus_read_i2c_block_data(client, reg, 1, data);

    return ret;
}

int spl06_write8(struct i2c_client *client, uint8_t reg, uint8_t val)
{
    int ret;

    ret = i2c_smbus_write_byte_data(client, reg, val);

    return ret;
}

static bool spl06_get_id(struct i2c_client *client)
{
    uint8_t id;
    int ret;
    bool result;

    ret = spl06_read8(client, (uint8_t)SPL06_REG_ID, &id);
    if (ret < 0) {
        printk("==%s== get id failed:%x\r\n", __func__, (unsigned int)id);
        result = false;
    } else {
        spl06_calib.id = id;
        printk("==%s== %x\r\n", __func__, (unsigned int)id);
        result = true;
    }
    return result;
}

static int spl06_detect(struct i2c_client *client, struct i2c_board_info *info)
{
    pr_info("%s: addr=0x%x\n", __func__, client->addr);
    strlcpy(info->type, SENSOR_NAME, I2C_NAME_SIZE);
    return 0;
}

int spl06_readCoefficients(struct i2c_client *client)
{
    uint8_t buf[18];
    uint32_t h;
    uint32_t m;
    uint32_t l;

    i2c_smbus_read_i2c_block_data(client, (uint8_t)SPL06_REG_CONF, 18, buf);

    h = (uint32_t)buf[0];
    l = (uint32_t)buf[1];
    spl06_calib.c0 = (int16_t)(uint32_t)((h << 4U) | (l >> 4U));
    spl06_calib.c0 = ((spl06_calib.c0 & (int16_t)0x0800U) != 0) ? (int16_t)(uint32_t)((uint32_t)0xF000U | (uint32_t)(uint16_t)spl06_calib.c0) : spl06_calib.c0;
    h = (uint32_t)buf[1];
    l = (uint32_t)buf[2];
    spl06_calib.c1 = (int16_t)(uint32_t)(((h & 0x0FU) << 8U) | l);
    spl06_calib.c1 = ((spl06_calib.c1 & (int16_t)0x0800U) != 0) ? (int16_t)(uint32_t)((uint32_t)0xF000U | (uint32_t)(uint16_t)spl06_calib.c1) : spl06_calib.c1;
    h = (uint32_t)buf[3];
    m = (uint32_t)buf[4];
    l = (uint32_t)buf[5];
    spl06_calib.c00 = (int32_t)(uint32_t)((h << 12U) | (m << 4U) | (l >> 4U));
    spl06_calib.c00 = ((spl06_calib.c00 & (int32_t)0x080000U) != 0) ? (int32_t)(uint32_t)((uint32_t)0xFFF00000U | (uint32_t)spl06_calib.c00) : spl06_calib.c00;
    h = (uint32_t)buf[5];
    m = (uint32_t)buf[6];
    l = (uint32_t)buf[7];
    spl06_calib.c10 = (int32_t)(uint32_t)(((h & 0x0FU) << 16U) | (m << 8U) | l);
    spl06_calib.c10 = ((spl06_calib.c10 & (int32_t)0x080000U) != 0) ? (int32_t)(uint32_t)((uint32_t)0xFFF00000U | (uint32_t)spl06_calib.c10) : spl06_calib.c10;
    h = (uint32_t)buf[8];
    l = (uint32_t)buf[9];
    spl06_calib.c01 = (int16_t)(uint32_t)((h << 8U) | l);
    h = (uint32_t)buf[10];
    l = (uint32_t)buf[11];
    spl06_calib.c11 = (int16_t)(uint32_t)((h << 8U) | l);
    h = (uint32_t)buf[12];
    l = (uint32_t)buf[13];
    spl06_calib.c20 = (int16_t)(uint32_t)((h << 8U) | l);
    h = (uint32_t)buf[14];
    l = (uint32_t)buf[15];
    spl06_calib.c21 = (int16_t)(uint32_t)((h << 8U) | l);
    h = (uint32_t)buf[16];
    l = (uint32_t)buf[17];
    spl06_calib.c30 = (int16_t)(uint32_t)((h << 8U) | l);

    return 0;
}

void spl06_rateset(struct i2c_client *client, uint8_t iSensor, uint8_t u8SmplRate, uint8_t u8OverSmpl)
{
    uint8_t reg = 0U;
    int32_t i32kPkT = 0;

    switch (u8SmplRate) {
        case 2U:
            reg |= (uint8_t)(1U << 4U);
            break;
        case 4U:
            reg |= (uint8_t)(2U << 4U);
            break;
        case 8U:
            reg |= (uint8_t)(3U << 4U);
            break;
        case 16U:
            reg |= (uint8_t)(4U << 4U);
            break;
        case 32U:
            reg |= (uint8_t)(5U << 4U);
            break;
        case 64U:
            reg |= (uint8_t)(6U << 4U);
            break;
        case 128U:
            reg |= (uint8_t)(7U << 4U);
            break;
        case 1U:
        default:
            break;
    }

    switch (u8OverSmpl) {
        case 2U:
            reg |= 1U;
            i32kPkT = 1572864;
            break;
        case 4U:
            reg |= 2U;
            i32kPkT = 3670016;
            break;
        case 8U:
            reg |= 3U;
            i32kPkT = 7864320;
            break;
        case 16U:
            i32kPkT = 253952;
            reg |= 4U;
            break;
        case 32U:
            i32kPkT = 516096;
            reg |= 5U;
            break;
        case 64U:
            i32kPkT = 1040384;
            reg |= 6U;
            break;
        case 128U:
            i32kPkT = 2088960;
            reg |= 7U;
            break;
        case 1U:
        default:
            i32kPkT = 524288;
            break;
    }

    if (iSensor == (uint8_t)PRESSURE_SENSOR) {
        spl06_calib.kP = i32kPkT;
        (void)spl06_write8(client, (uint8_t)SPL06_REG_PRS_CFG, reg);
        if (u8OverSmpl > 8U) {
            (void)spl06_read8(client, (uint8_t)SPL06_REG_CFG, &reg);
            reg |= 0x04U;
            (void)spl06_write8(client, (uint8_t)SPL06_REG_CFG, reg);
        } else {
            (void)spl06_read8(client, (uint8_t)SPL06_REG_CFG, &reg);
            reg &= (uint8_t)(~0x04U);
            (void)spl06_write8(client, (uint8_t)SPL06_REG_CFG, reg);
        }
    }

    if (iSensor == (uint8_t)TEMPERATURE_SENSOR) {
        spl06_calib.kT = i32kPkT;
        reg |= 0x80U;
        (void)spl06_write8(client, (uint8_t)SPL06_REG_TMP_CFG, reg);
        if (u8OverSmpl > 8U) {
            (void)spl06_read8(client, (uint8_t)SPL06_REG_CFG, &reg);
            reg |= 0x08U;
            (void)spl06_write8(client, (uint8_t)SPL06_REG_CFG, reg);
        } else {
            (void)spl06_read8(client, (uint8_t)SPL06_REG_CFG, &reg);
            reg &= (uint8_t)(~0x08U);
            (void)spl06_write8(client, (uint8_t)SPL06_REG_CFG, reg);
        }
    }
}

static int spl06_init_client(struct i2c_client *client)
{
    int ret;

    ret = spl06_readCoefficients(client);
    if (ret >= 0) {
        spl06_rateset(client, (uint8_t)PRESSURE_SENSOR, 32U, 16U);
        spl06_rateset(client, (uint8_t)TEMPERATURE_SENSOR, 4U, 4U);
        (void)spl06_write8(client, (uint8_t)SPL06_REG_MEAS_CFG, (uint8_t)((unsigned int)CONTINUOUS_P_AND_T + 4U));
        printk("==%s== done\r\n", __func__);
    } else {
        ret = -1;
    }

    return ret;
}

static int spl06_measure(struct i2c_client *client, struct spl06_report_s *pf)
{
    int ret;
    uint8_t buf[6];
    uint32_t h;
    uint32_t m;
    uint32_t l;

    ret = i2c_smbus_read_i2c_block_data(client, (uint8_t)SPL06_REG_PRE, 6, buf);
    if (ret >= 0) {
        h = (uint32_t)buf[3];
        m = (uint32_t)buf[4];
        l = (uint32_t)buf[5];
        pf->rawTemp = (int32_t)(uint32_t)((h << 16U) | (m << 8U) | l);
        pf->rawTemp = ((pf->rawTemp & (int32_t)0x800000U) != 0) ? (int32_t)(uint32_t)((uint32_t)0xFF000000U | (uint32_t)pf->rawTemp) : pf->rawTemp;

        h = (uint32_t)buf[0];
        m = (uint32_t)buf[1];
        l = (uint32_t)buf[2];
        pf->rawPre = (int32_t)(uint32_t)((h << 16U) | (m << 8U) | l);
        pf->rawPre = ((pf->rawPre & (int32_t)0x800000U) != 0) ? (int32_t)(uint32_t)((uint32_t)0xFF000000U | (uint32_t)pf->rawPre) : pf->rawPre;

        (void)memcpy(&(pf->calib), &spl06_calib, sizeof(spl06_calib_data));
    } else {
        ret = -1;
    }

    return ret;
}

int spl06_open(struct inode *inode, struct file *filp)
{
    int ret;

    (void)inode;
    (void)filp;

    printk("==%s==\r\n", __func__);

    ret = -1;
    if (spl06_get_id(spl06_i2c_client) == true) {
        ret = spl06_init_client(spl06_i2c_client);
        if (ret < 0) {
            ret = -1;
        }
    }

    return ret;
}

int spl06_release(struct inode *inode, struct file *filp)
{
    (void)inode;
    (void)filp;
    printk("==%s==\r\n", __func__);
    return 0;
}

static ssize_t spl06_read(struct file *filp, char __user *buf, size_t size, loff_t *ppos)
{
    int ret;
    struct spl06_report_s data;
    ssize_t result;

    (void)filp;
    (void)size;
    (void)ppos;

    ret = spl06_measure(spl06_i2c_client, &data);
    if (ret >= 0) {
        (void)copy_to_user(buf, (void *)&data, sizeof(data));
        result = 1;
    } else {
        result = -1;
    }

    return result;
}

static const struct file_operations spl06_fops = {
    .owner   = THIS_MODULE,
    .read    = spl06_read,
    .open    = spl06_open,
    .release = spl06_release,
};

static int spl06_probe(struct i2c_client *client, const struct i2c_device_id *id)
{
    (void)id;

    printk("==%s==\r\n", __func__);
    if ((spl06_i2c_client == NULL) && (client != NULL)) {
        client->max_speed = SENSOR_I2C_SPEED;
        spl06_i2c_client = client;
    }

    if (spl06_i2c_client == NULL) {
        printk("==%s== failed\r\n", __func__);
    }

    return 0;
}

static int spl06_remove(struct i2c_client *client)
{
    (void)client;
    return 0;
}

static const struct i2c_device_id spl06_id[] = {
    { SENSOR_NAME, 1 },
    { }
};
MODULE_DEVICE_TABLE(i2c, spl06_id);

static struct i2c_driver spl06_driver = {
    .class       = I2C_CLASS_HWMON,
    .driver      = {
        .name   = SENSOR_NAME,
        .owner  = THIS_MODULE,
    },
    .probe       = spl06_probe,
    .remove      = spl06_remove,
    .id_table    = spl06_id,
    .detect      = spl06_detect,
    .address_list = normal_i2c,
};

static int __init spl06_init(void)
{
    int ret = -1;
    int result;

    printk("==%s==\r\n", __func__);

    ret = i2c_add_driver(&spl06_driver);
    if (ret >= 0) {
        result = alloc_chrdev_region(&devno, 0, 1, "spl06");
        if (result >= 0) {
            /* cppcheck-suppress misra-c2012-11.9 */
cdev = (struct cdev *)cdev_alloc();
            cdev_init(cdev, &spl06_fops);
            cdev->owner = THIS_MODULE;
            result = cdev_add(cdev, devno, 1);
            if (result >= 0) {
            if ((result >= 0) != 0) {            /* cppcheck-suppress misra-c2012-11.9 */
cls = class_create(THIS_MODULE, "spl06");
                if ((bool)(IS_ERR(cls) == 0)) {
                    /* cppcheck-suppress misra-c2012-11.9 */
device = device_create(cls, NULL, devno, NULL, "spl06");
                    if ((bool)(IS_ERR(device) == 0)) {
                        ret = 0;
                    } else {
                        ret = (int)PTR_ERR(device);
                        printk("==%s== device_create failed:%d\r\n", __func__, ret);
                    }
                } else {
                    ret = (int)PTR_ERR(cls);
                    printk("==%s== class_create failed:%d\r\n", __func__, ret);
                }
            } else {
                printk("==%s== cdev_add failed\r\n", __func__);
                ret = result;
            }
        } else {
            printk("==%s== alloc_chrdev_region failed\r\n", __func__);
            ret = result;
        }
    } else {
        printk(KERN_INFO "add spl06 i2c driver failed\n");
        ret = -ENODEV;
    }

    printk("==%s== done:%d\r\n", __func__, result);

    return ret;
}

static void __exit spl06_exit(void)
{
    printk(KERN_INFO "remove spl06 i2c driver.\n");
    device_destroy(cls, devno);
    class_destroy(cls);
    cdev_del(cdev);
    unregister_chrdev_region(devno, 1);
    i2c_del_driver(&spl06_driver);
}

module_init(spl06_init);
module_exit(spl06_exit);

MODULE_DESCRIPTION("spl06 barometer Sensor driver");
MODULE_LICENSE("GPL");
MODULE_VERSION("1.1");
