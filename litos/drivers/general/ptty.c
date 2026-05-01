/**
 * @file ptty.c
 * @brief 伪终端（Pseudo TTY）设备实现
 *
 * 实现成对伪终端设备。两个配对的 PTTY 设备通过各自的环形缓冲区
 * 和互斥锁实现双向数据传输。数据写入一端后，另一端可读取。
 *
 * 典型拓扑：
 * @code
 *   App A --写--> ptty_former.buf ---读--> ptty_latter --> App B
 *   App B --写--> ptty_latter.buf  ---读--> ptty_former --> App A
 * @endcode
 *
 * @author 自动生成
 * @date    2025-01-01
 * @version 1.0
 *
 * ChangeLog:
 * - 2025-01-01: 初始版本
 */

#include "ptty.h"

/**
 * @brief 初始化 PTTY 设备
 *
 * 创建互斥锁、初始化环形缓冲区、设置初始化标志。
 * 如果配对设备已初始化，同时清除其缓冲区。
 *
 * @param[in] dev LiteOS 设备指针（实为 struct ptty_device_s *）
 *
 * @retval 0  初始化成功
 * @retval -1 初始化失败（互斥锁创建或获取超时）
 */
static int32_t ptty_init(struct lt_dev_s *dev)
{
    int32_t result = -1;
    struct ptty_device_s *ptty = (struct ptty_device_s *)dev;

    if(ptty->inited == false){
        ptty->mutex = lt_mutex_create();

        if(lt_mutex_take(ptty->mutex,PTTY_IO_TIMEOUT) == LT_OK){
            (void)ring_buffer_init(&(ptty->buf), ptty->mem, PTTY_BUFFER_SIZE);
            lt_mutex_release(ptty->mutex);
            ptty->inited = true;
            result = 0;
        }
    }else{
        result = 0;
    }

    if(result == 0){
        if(ptty->far != NULL){
            if(ptty->far->inited == true){
                if(lt_mutex_take(ptty->far->mutex,PTTY_IO_TIMEOUT) == LT_OK){
                    (void)ring_buffer_clear(&(ptty->far->buf));
                    lt_mutex_release(ptty->far->mutex);
                }
            }
        }
    }

    return result;
}

/**
 * @brief 打开 PTTY 设备
 *
 * 当前为占位实现。
 *
 * @param[in] dev   LiteOS 设备指针
 * @param[in] oflag 打开标志
 *
 * @return 0 始终返回成功
 */
static int32_t ptty_open(struct lt_dev_s *dev, uint16_t oflag)
{
    (void)dev;
    (void)oflag;

    return 0;
}

/**
 * @brief 向 PTTY 设备写入数据
 *
 * 将数据写入自身的环形缓冲区，配对设备可通过 ptty_read 读取。
 *
 * @param[in] dev    LiteOS 设备指针
 * @param[in] buffer 待写入数据缓冲区
 * @param[in] size   写入数据大小（字节）
 * @param[in] pos    写入位置（未使用）
 *
 * @retval >0 成功写入的字节数
 * @retval 0  设备未初始化
 * @retval -1 互斥锁超时
 */
static int32_t  ptty_write(struct lt_dev_s *dev, const void *buffer, int32_t size,int32_t pos)
{
    int ret;
    struct ptty_device_s *ptty = (struct ptty_device_s *)dev;

    (void)pos;

    if(ptty->inited == true){
        if(lt_mutex_take(ptty->mutex,PTTY_IO_TIMEOUT) == LT_OK){
            ret = (int)ring_buffer_put(&(ptty->buf), buffer, size);
            lt_mutex_release(ptty->mutex);
            ptty->inited = true;
        }else{
            ret = -1;
        }
    }else{
        ret = 0;
    }

    return ret;
}

/**
 * @brief 从 PTTY 设备读取数据
 *
 * 从配对设备的环形缓冲区中读取数据（读取对方写入的数据）。
 *
 * @param[in]  dev    LiteOS 设备指针
 * @param[out] buffer 读取数据缓冲区
 * @param[in]  size   期望读取的字节数
 * @param[in]  pos    读取位置（未使用）
 *
 * @retval >0 成功读取的字节数
 * @retval 0  配对设备未初始化或无数据
 * @retval -1 互斥锁超时
 * @retval -2 配对设备指针为空
 */
static int32_t ptty_read(struct lt_dev_s *dev, void *buffer, int32_t size, int32_t pos)
{
    int ret;
    struct ptty_device_s *ptty = (struct ptty_device_s *)dev;

    (void)pos;

    if(ptty->far != NULL){
        if(ptty->far->inited == true){
            if(lt_mutex_take(ptty->far->mutex,PTTY_IO_TIMEOUT) == LT_OK){
                ret = (int)ring_buffer_get(&(ptty->far->buf), buffer, size);
                lt_mutex_release(ptty->far->mutex);
            }else{
                ret = -1;
            }
        }else{
            ret = 0;
        }
    }else{
        ret = -2;
    }
	return ret;
}

/**
 * @brief 注册一对 PTTY 设备
 *
 * 初始化两个设备的操作函数表，设置互相的 far 指针，
 * 并将它们注册到 LiteOS 设备框架。
 *
 * @param[in]  former      前向设备实例指针
 * @param[in]  former_name 前向设备名称（如 "ptty0"）
 * @param[in]  latter      后向设备实例指针
 * @param[in]  latter_name 后向设备名称（如 "ptty1"）
 *
 * @return 0 注册成功
 */
int ptty_register(struct ptty_device_s *former, char* former_name, struct ptty_device_s *latter, char* latter_name)
{
    struct lt_dev_s *dev = (struct lt_dev_s *)former;

    dev->init  = ptty_init;
    dev->open  = ptty_open;
    dev->read  = ptty_read;
    dev->write = ptty_write;

    former->far = latter;
    former->inited = false;

    (void)lt_dev_register(dev, former_name, O_RDWR);

    dev = (struct lt_dev_s *)latter;

    dev->init  = ptty_init;
    dev->open  = ptty_open;
    dev->read  = ptty_read;
    dev->write = ptty_write;

    latter->far = former;
    latter->inited = false;

    (void)lt_dev_register(dev, latter_name, O_RDWR);
    
    return 0;
}
