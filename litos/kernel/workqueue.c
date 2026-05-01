/**
 * @file    workqueue.c
 * @brief   工作队列功能实现
 * @author  LITOS Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - 2025-01-01  initial version
 *
 * @details 实现基于链表的工作队列管理，
 *          工作线程循环遍历列表依次执行各工作项。
 */
#include "workqueue.h"

/**
 * @brief  工作队列线程函数（内部使用）
 * @param  arg  指向 lt_workqueue_s 的指针
 * @note   循环遍历工作队列链表，依次执行每个工作项的处理函数。
 *         到达链表末尾后回到链表头部，实现循环调度。
 */
static void lt_workqueue_thread(void *arg)
{
	struct lt_workqueue_s *wque;
	struct lt_work_s      *work;
	struct lt_worklist_s  *list;

	/* cppcheck-suppress misra-c2012-11.5 */
	wque = (struct lt_workqueue_s *)arg;
	list = wque->list;

	for (;;){
		work = list->work;
		if (work != NULL){
			work->worker(work->arg);
		}
		if (list->next != NULL){
			list = list->next;
		} else {
			list = wque->list;
		}
	}
}

/**
 * @brief  启动工作队列
 * @param  wque  工作队列指针
 * @note   当前为桩函数，尚未实现完整的创建工作队列线程逻辑
 */
extern void lt_workqueue_start(struct lt_workqueue_s *wque)
{
    (void)wque;
}
