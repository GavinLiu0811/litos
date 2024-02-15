#include "workqueue.h"


void lt_workqueue_thread(void *arg)
{
	struct lt_workqueue_s *wque;
	struct lt_work_s      *work;
	struct lt_worklist_s  *list;
	
	wque = (struct lt_workqueue_s *)arg;
	list = wque->list;

 
	
	while(1){
		work = list->work;
		if(work != NULL){
			work->worker(work->arg);
		}
		if(list->next != NULL){
			list = list->next;
		}else{
			list = wque->list;
		}
	}
	
}

void lt_workqueue_start(struct lt_workqueue_s *wque)
{
	
}
void lt_workqueue_stop(struct lt_workqueue_s *wque);
void lt_work_add(struct lt_workqueue_s *wque,struct lt_work_s *work);
void lt_work_remove(struct lt_workqueue_s *wque,struct lt_work_s *work);
