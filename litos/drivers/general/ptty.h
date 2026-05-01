/**
 * @file ptty.h
 * @brief 伪终端（Pseudo TTY）设备头文件
 *
 * 定义了一个成对出现的伪终端设备模型，两个端点通过环形缓冲区
 * 背靠背连接，实现进程间数据的双向转发。
 *
 * @note 典型用途：Shell 与外部接口之间的数据通道，
 *       一端写入的数据可从另一端读出，反之亦然。
 *
 * @author 自动生成
 * @date    2025-01-01
 * @version 1.0
 *
 * ChangeLog:
 * - 2025-01-01: 初始版本
 */

#ifndef PTTY_H
#define PTTY_H

#include "litos.h"
#include "device.h"
#include "ringbuffer.h"


#ifdef __cplusplus
extern "C" {
#endif

/**
 * @name PTTY 常量定义
 * @{
 */
enum {
    PTTY_BUFFER_SIZE = 256, /**< 每个 PTTY 端点的环形缓冲区大小（字节） */
    PTTY_IO_TIMEOUT = 128   /**< 互斥锁超时时间（系统 tick） */
};
/** @} */

/**
 * @struct ptty_device_s
 * @brief 伪终端设备结构体
 *
 * 一个 PTTY 设备包含自身的环形缓冲区（写入端），
 * 并通过 far 指针指向配对设备（读取端）。
 * 配对的两个端点交换数据：A 写入的数据从 B 读出。
 */
struct ptty_device_s{
    struct lt_dev_s self;                          /**< LiteOS 设备基础结构 */
    struct ptty_device_s *far;                     /**< 指向配对 PTTY 设备的指针 */
    struct ring_buffer_s buf;                      /**< 环形数据缓冲区 */
    char mem[PTTY_BUFFER_SIZE];                    /**< 缓冲区存储空间 */
    mutex_t mutex;                                 /**< 互斥锁，保护缓冲区访问 */
    bool inited;                                   /**< 初始化完成标志 */
};

/**
 * @brief 注册一对伪终端设备
 *
 * 创建两个配对的 PTTY 设备并注册到 LiteOS 设备框架。
 * 两个设备的缓冲区相互关联，former 写入的数据可从 latter 读出，
 * latter 写入的数据可从 former 读出。
 *
 * @param[in]  former      前向设备指针
 * @param[in]  former_name 前向设备注册名称
 * @param[in]  latter      后向设备指针
 * @param[in]  latter_name 后向设备注册名称
 *
 * @return 0 注册成功
 */
int ptty_register(struct ptty_device_s *former, char* former_name, struct ptty_device_s *latter, char* latter_name);

#ifdef __cplusplus
}
#endif

#endif
