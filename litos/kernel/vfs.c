#include "vfs.h"
#include "string.h"

static struct file_node_s root_file;


void vfs_init(void)
{
	strcpy(root_file.name,"/\0");
	root_file.lock = lt_mutex_create();
	root_file.type  = FILE_TYPT_DIR;
	root_file.priv_data = NULL;
	
	root_file.next  = NULL;
	root_file.upper = NULL;
	root_file.lower = NULL;
}

struct file_node_s * vfs_find_node_in_next(struct file_node_s *node,char *name)
{
	struct file_node_s *next = node;
	
	while(next != NULL){
		if(strcmp(next->name,name) == 0){
			return next;
		}
	}
	return NULL;
}

int  vfs_register(struct file_node_s *file,const char *path,uint16_t flags)
{
	if(path != NULL){
		if(path[0] != '/'){
			return -1;
		}
	}
	
	
	
	
}
int  vfs_unregister(struct file_node_s *file);