/**
 * @file    mm.c
 * @brief   内存管理功能实现，代理到 FreeRTOS 堆管理函数
 * @author  LITOS Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - 2025-01-01  initial version
 */
#include "mm.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  动态分配内存
 * @param  size  申请的内存大小（字节）
 * @return 成功返回内存指针，失败返回 NULL
 * @note   代理到 FreeRTOS 的 pvPortMalloc()
 */
void *lt_malloc(int size)
{
	return pvPortMalloc(size);
}

/**
 * @brief  释放动态分配的内存
 * @param  pv  待释放的内存指针
 * @note   代理到 FreeRTOS 的 vPortFree()
 */
void lt_free(void* pv)
{
	vPortFree(pv);
}


#ifdef __cplusplus
}
#endif
