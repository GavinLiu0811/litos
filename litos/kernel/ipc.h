/**
 * @file    ipc.h
 * @brief   进程间通信（IPC）接口定义，包括队列、互斥量和信号量
 * @author  LITOS Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - 2025-01-01  initial version
 */
#ifndef _LITOS_IPC_H_
#define _LITOS_IPC_H_

#include "litos_port.h"


#ifdef __cplusplus
extern "C" {
#endif

/*==================== 队列 Queue ====================*/

/**
 * @brief  创建消息队列
 * @param  queue_length  队列可容纳的消息个数
 * @param  item_size     每个消息的大小（字节）
 * @return 成功返回队列句柄，失败返回 NULL
 */
queue_t lt_queue_create(const unsigned int queue_length, const unsigned int item_size);

/**
 * @brief  发送消息到队列
 * @param  que      队列句柄
 * @param  buffer   消息数据缓冲区指针
 * @param  timeout  等待超时时间（tick），LT_WAIT_FOREVER 表示无限等待
 * @param  pos      插入位置（队首/队尾/覆盖）
 * @retval LT_OK        发送成功
 * @retval LT_ERR_FULL  队列已满
 */
lt_status lt_queue_send(queue_t que, const void * const buffer, unsigned int timeout, queue_position pos);

/**
 * @brief  从队列接收消息
 * @param  que      队列句柄
 * @param  buffer   消息数据接收缓冲区指针
 * @param  timeout  等待超时时间（tick）
 * @retval LT_OK         接收成功
 * @retval LT_ERR_EMPTY  队列为空
 * @retval LT_ERR        接收失败
 */
lt_status lt_queue_recv(queue_t que, void* buffer, unsigned int timeout);

/**
 * @brief  删除消息队列
 * @param  que  队列句柄
 * @retval LT_OK        删除成功
 * @retval LT_ERR_EMPTY  队列句柄为空
 */
lt_status lt_queue_delete(queue_t que);


/*==================== 互斥量 Mutex ====================*/

/**
 * @brief  创建互斥量
 * @return 成功返回互斥量句柄，失败返回 NULL
 */
mutex_t lt_mutex_create(void);

/**
 * @brief  获取（锁定）互斥量
 * @param  lock      互斥量句柄
 * @param  millisec  等待超时时间（毫秒）
 * @retval LT_OK  获取成功
 * @retval LT_ERR 获取失败（超时或在 ISR 中调用）
 * @retval LT_ERR_EMPTY  句柄为空
 * @note   不能在 ISR 中调用
 */
lt_status lt_mutex_take(mutex_t lock, uint32_t millisec);

/**
 * @brief  释放（解锁）互斥量
 * @param  lock  互斥量句柄
 * @retval LT_OK  释放成功
 * @retval LT_ERR 释放失败（或在 ISR 中调用）
 * @note   不能在 ISR 中调用
 */
lt_status lt_mutex_release(mutex_t lock);

/**
 * @brief  删除互斥量
 * @param  lock  互斥量句柄
 * @retval LT_OK        删除成功
 * @retval LT_ERR       删除失败（在 ISR 中调用）
 * @retval LT_ERR_EMPTY  句柄为空
 * @note   不能在 ISR 中调用
 */
lt_status lt_mutex_delete(mutex_t lock);


/*==================== 信号量 Semaphore ====================*/

/**
 * @brief  创建计数信号量
 * @param  count  信号量的最大计数值
 * @return 成功返回信号量句柄，失败返回 NULL
 */
sem_t lt_semaphore_create(int32_t count);

/**
 * @brief  等待（获取）信号量
 * @param  sem      信号量句柄
 * @param  timeout  等待超时时间（毫秒）
 * @retval LT_OK  获取成功
 * @retval LT_ERR 获取失败（超时或句柄无效）
 * @retval LT_ERR_EMPTY  句柄为空
 * @note   可在 ISR 中调用，ISR 中不支持超时等待
 */
lt_status lt_semaphore_wait(sem_t sem, uint32_t timeout);

/**
 * @brief  释放（给予）信号量
 * @param  sem  信号量句柄
 * @retval LT_OK  释放成功
 * @retval LT_ERR 释放失败（句柄无效）
 * @note   可在 ISR 中调用
 */
lt_status lt_semaphore_release(sem_t sem);

/**
 * @brief  删除信号量
 * @param  sem  信号量句柄
 * @retval LT_OK  删除成功
 * @retval LT_ERR 删除失败（在 ISR 中调用）
 * @note   不能在 ISR 中调用
 */
lt_status lt_semaphore_delete(sem_t sem);


#ifdef __cplusplus
}
#endif

#endif
