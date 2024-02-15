#ifndef _LITOS_WORKQUEUE_H_
#define _LITOS_WORKQUEUE_H_

#include "thread.h"

struct lt_work_data{
	void *priv;
	void *publ;
};

struct lt_work_s{
	char name[LT_MAX_OBJ_NAME_LEN];
	int  (*init)(void);
	void (*worker)(struct lt_work_data *arg);
	struct lt_work_data *arg;
	int  interval;
	
	int  cpu_usage;
};

struct lt_worklist_s{
	struct lt_work_s *work;
	struct lt_worklist_s *next;
};

struct lt_workqueue_s{
	struct lt_worklist_s *list;
	tid_t tid;
};


void lt_workqueue_start(struct lt_workqueue_s *wque);
void lt_workqueue_stop(struct lt_workqueue_s *wque);
void lt_work_add(struct lt_workqueue_s *wque,struct lt_work_s *work);
void lt_work_remove(struct lt_workqueue_s *wque,struct lt_work_s *work);


#endif
