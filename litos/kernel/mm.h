/**
 * @file    mm.h
 * @brief   内存管理接口定义，封装 FreeRTOS 堆管理
 * @author  LITOS Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - 2025-01-01  initial version
 */
#ifndef _LITOS_MM_H_
#define _LITOS_MM_H_

#include <litos_port.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  动态分配内存
 * @param  size  申请的内存大小（字节）
 * @return 成功返回内存指针，失败返回 NULL
 */
void *lt_malloc(int size);

/**
 * @brief  释放动态分配的内存
 * @param  pv  待释放的内存指针
 */
void lt_free(void* pv);

#ifdef __cplusplus
}
#endif


#endif
