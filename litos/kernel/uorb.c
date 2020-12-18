/** ******************************************************************************
  * @file    uorb.c                                                              *
  * @author  Gavin Liu                                                           *
  * @version V1.0.0                                                              *
  * @date    28-Nov-2014                                                         *
  * @brief   implementation of micro object request broker                       *
  *                                                                              *
  * ChangeLog: 1. create file                      @ 28-Nov-2014 by Gavin Liu    *
  *            2. porting to Litos                 @ 19-Aug-2017 by Gavin Liu    *
  *                                                                              *
  ********************************************************************************
  *                                                                              *
  ********************************************************************************/

#include "uorb.h"
#include "string.h"

struct orb_topic_s orb_nodes;
mutex_t orb_nodes_lock;

/**
  * @name   orb_init
  * @brief  initialize orb 
  * @param  none
  * @retval 0 means ok, -1 means failed.
  */
  
int32_t  orb_init(void)
{
	orb_nodes_lock = lt_mutex_create();
	if(orb_nodes_lock == NULL){
		return -1;
	}
	memset(&orb_nodes,0x00,sizeof(orb_nodes_lock));
	memcpy(orb_nodes.name,"head",5);
    return 0;
}

/**
  * @name   orb_advertise
  * @brief  advertise a orb topic
  * @param  *name: name of topic
  *          size: size of topic data
  * @retval the pointer to advertised topic, NULL means failed.
  */

orb_topic_t  orb_advertise(char *name,int32_t size)
{
	struct orb_topic_s *ptr = &orb_nodes;
	struct orb_topic_s *new_topic;
	int32_t name_len = strlen((const char *)name);
	
	name_len = name_len > LT_MAX_OBJ_NAME_LEN ? LT_MAX_OBJ_NAME_LEN : name_len;
    
	if(lt_mutex_take(orb_nodes_lock,1000) == LT_OK){
        /* find out tail of topic list */
        while(ptr->next != NULL){
            if(strncmp((const char *)ptr->name,(const char *)name,name_len) == 0){
                /* topic is exist */
                return NULL;
            }
            ptr = ptr->next;
        }
        lt_mutex_release(orb_nodes_lock);
    }else{
        return NULL;
    }
	
	new_topic = (struct orb_topic_s *)lt_malloc(sizeof(struct orb_topic_s));
	if(new_topic == NULL){
		/* out of memory */
		return NULL;
	}
    
    /* advertiser is not supported for now */
	memset(new_topic,0x00,sizeof(struct orb_topic_s));
    
    new_topic->lock = lt_mutex_create();
    if(new_topic->lock == NULL){
        /* failed to create mutex */
        lt_free(new_topic);
        return NULL;
    }
    
	new_topic->data = lt_malloc(size);
	if(new_topic->data == NULL){
		/* out of memory */
		lt_free(new_topic);
		return NULL;
	}
    new_topic->size = size;
	memset(new_topic->data,0x00,size);
	memcpy(new_topic->name,name,name_len);
    new_topic->advertiser = lt_thread_self();
    
	
    lt_enter_critical();
	ptr->next = new_topic;
    lt_exit_critical();
    
	return (orb_topic_t)new_topic;
}

/**
  * @name   orb_subscribe
  * @brief  subscribe a orb topic
  * @param  *name: name of topic
  *         
  * @retval the pointer to connection id between subscribed topic and self, NULL means failed.
  */

orb_id_t  orb_subscribe(char *name)
{
	struct orb_topic_s *topic_ptr = NULL;
	struct orb_topic_s *matched ;
	struct orb_subscriber_s *sub_ptr;
	struct orb_subscriber_s *new_sub;
    
    uint32_t matched_size;
    void    *matched_data;
	int32_t  name_len = strlen((const char *)name);

	name_len = name_len > LT_MAX_OBJ_NAME_LEN ? LT_MAX_OBJ_NAME_LEN : name_len;
	
	matched = NULL;
    if(lt_mutex_take(orb_nodes_lock,1000) == LT_OK){
        topic_ptr = &orb_nodes;
        while(topic_ptr != NULL){
            if(strncmp((const char *)topic_ptr->name,(const char *)name,name_len) == 0){
                matched      = topic_ptr;
                matched_size = topic_ptr->size;
                matched_data = topic_ptr->data;
            }
            topic_ptr = topic_ptr->next;
        }
        if(matched == NULL){
            /* the topic specified by name is not exist */
            lt_mutex_release(orb_nodes_lock);
            return NULL;
        }
        lt_mutex_release(orb_nodes_lock);
    }
	
	new_sub = (struct orb_subscriber_s *)lt_malloc(sizeof(struct orb_subscriber_s));
	if(new_sub == NULL){
		/* out of memory */
		return NULL;
	}
	
	memset(new_sub,0x00,sizeof(struct orb_subscriber_s));
	
	new_sub->sem = lt_semaphore_create(1);
    if(new_sub->sem == NULL){
        lt_free(new_sub);
        return NULL;
    }
    new_sub->subscriber = lt_thread_self();
	new_sub->next = NULL;
    new_sub->size = matched_size;
    new_sub->data = matched_data;
	
	if(lt_mutex_take(matched->lock,1000) == LT_OK){
        if(matched->subscribers == NULL){
            matched->subscribers = new_sub;
        }else{
            sub_ptr = matched->subscribers;
            while(sub_ptr->next != NULL){
                /* we should check if current thread has subscribed already in here*/
                sub_ptr = sub_ptr->next;
            }
            sub_ptr->next = new_sub;
        }
        lt_mutex_release(matched->lock);
    }
	return new_sub;
}

/**
  * @name   orb_publish
  * @brief  publish new data to a orb topic
  * @param   topic    : the pointer to advertised topic
  *         *buffer   : the pointer to data need to be published.
  *          size     : size of data need to be published.
  * @retval size of data published, -1 means failed.
  */

int32_t  orb_publish(orb_topic_t topic,void *buffer,int size)
{
    struct orb_topic_s *tpc = (struct orb_topic_s *)topic;
    struct orb_subscriber_s *subscriber = NULL;
    if(tpc == NULL){
        return -1;
    }  
    
    if(tpc->size != size){
        return -1;
    }

    lt_enter_critical();
    memcpy(tpc->data,buffer,size);
    subscriber = tpc->subscribers;
    lt_exit_critical();
    
    if(lt_mutex_take(tpc->lock,0) == LT_OK){
        while(subscriber != NULL){
            lt_semaphore_release(subscriber->sem);
            subscriber = subscriber->next;
        }
        lt_mutex_release(tpc->lock);
    }else{
        return -1;
    }
    
    return 0;
}


/**
  * @name   orb_copy
  * @brief  copy a data after a orb topic is updated 
  * @param      *id      : the pointer to connection id between subscribed topic and self.
  *              buffer  : the pointer to data need to be published.
  *              timeout : maximum waiting time when topic is not updated,0 means no waiting.
  * @retval the operation status, size of data when updated, 0 when unupdated, -1 when error. 
  */
int32_t   orb_copy(orb_id_t id,void *buffer,int size,int timeout)
{
    struct orb_subscriber_s *sub = (struct orb_subscriber_s *)id;
    
    if(sub == NULL){
        return -1;
    }
    
    if(size != sub->size){
        return -1;
    }
    
    if(lt_semaphore_wait(sub->sem,timeout) == LT_OK){
        lt_enter_critical();
        memcpy(buffer,sub->data,size);
        lt_exit_critical();
    }else{
        return 0;
    }
    return size;
}
