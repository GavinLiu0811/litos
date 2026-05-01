/**
 * @file    workqueue.h
 * @brief   工作队列接口定义，提供周期性任务调度框架
 * @author  LITOS Team
 * @date    2025-01-01
 *
 * @par ChangeLog:
 * - 2025-01-01  initial version
 */
#ifndef _LITOS_WORKQUEUE_H_
#define _LITOS_WORKQUEUE_H_

#include "thread.h"

/**
 * @brief 工作项数据，包含私有和公共指针
 */
struct lt_work_data{
	void *priv;  /**< 私有数据指针 */
	void *publ;  /**< 公共数据指针 */
};

/**
 * @brief 工作项结构体
 */
struct lt_work_s{
	char name[LT_MAX_OBJ_NAME_LEN];  /**< 工作项名称                  */
	int  (*init)(void);               /**< 初始化函数指针              */
	void (*worker)(struct lt_work_data *arg);  /**< 工作处理函数指针 */
	struct lt_work_data *arg;         /**< 工作数据指针                */
	int  interval;                    /**< 执行间隔                    */
	
	int  cpu_usage;                   /**< CPU 占用率统计              */
};

/**
 * @brief 工作列表节点（单向链表）
 */
struct lt_worklist_s{
	struct lt_work_s *work;          /**< 指向工作项                  */
	struct lt_worklist_s *next;      /**< 下一节点                    */
};

/**
 * @brief 工作队列结构体
 */
struct lt_workqueue_s{
	struct lt_worklist_s *list;      /**< 工作列表头指针              */
	tid_t tid;                        /**< 工作队列线程句柄            */
};

/**
 * @brief  启动工作队列
 * @param  wque  工作队列指针
 */
void lt_workqueue_start(struct lt_workqueue_s *wque);

/**
 * @brief  停止工作队列
 * @param  wque  工作队列指针
 */
void lt_workqueue_stop(struct lt_workqueue_s *wque);

/**
 * @brief  向工作队列添加工作项
 * @param  wque  工作队列指针
 * @param  work  工作项指针
 */
void lt_work_add(struct lt_workqueue_s *wque, struct lt_work_s *work);

/**
 * @brief  从工作队列移除工作项
 * @param  wque  工作队列指针
 * @param  work  工作项指针
 */
void lt_work_remove(struct lt_workqueue_s *wque, struct lt_work_s *work);


#endif
