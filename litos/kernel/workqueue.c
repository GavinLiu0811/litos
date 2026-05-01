#include "workqueue.h"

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

extern void lt_workqueue_start(struct lt_workqueue_s *wque)
{
    (void)wque;
}
