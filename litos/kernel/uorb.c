/** ******************************************************************************
  * @file    uorb.c                                                              *
  * @author  Gavin Liu                                                           *
  * @version V1.1.1                                                              *
  * @date    28-Nov-2014                                                         *
  * @brief   implementation of micro object request broker                       *
  *                                                                              *
  * ChangeLog: 1. create file                      @ 28-Nov-2014 by Gavin Liu    *
  *            2. porting to Litos                 @ 19-Aug-2017 by Gavin Liu    *
  *            2. fix init issue                   @ 15-Apr-2025 by Gavin Liu    *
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
      memset(&orb_nodes, 0x00, sizeof(orb_nodes));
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
  
  orb_topic_t  orb_advertise(char *name, int32_t size)
  {
      struct orb_topic_s *ptr = &orb_nodes;
      struct orb_topic_s *new_topic = NULL;
      int32_t name_len = strlen((const char *)name);
      
      if(name_len > LT_MAX_OBJ_NAME_LEN){
          return NULL;
      }
      
      if(lt_mutex_take(orb_nodes_lock,1000) == LT_OK){
          /* find out tail of topic list */
          while(ptr->next != NULL){
              if(ptr->name_len == name_len){
                  if(strncmp((const char *)ptr->name,(const char *)name,name_len) == 0){
                      /* topic is existing, return existing topic*/
                      new_topic = ptr;
                      goto __OUT;
                  }
              }
              ptr = ptr->next;
          }
      }else{
          return NULL;
      }
      
      new_topic = (struct orb_topic_s *)lt_malloc(sizeof(struct orb_topic_s));
      if(new_topic == NULL){
          /* out of memory */
          goto __OUT;
      }
      
      /* advertiser is not supported for now */
      memset(new_topic,0x00,sizeof(struct orb_topic_s));
      
      new_topic->lock = lt_mutex_create();
      if(new_topic->lock == NULL){
          /* failed to create mutex */
          lt_free(new_topic);
          new_topic = NULL;
          goto __OUT;
      }
      
      new_topic->data = lt_malloc(size);
      if(new_topic->data == NULL){
          /* out of memory */
          lt_free(new_topic);
          new_topic = NULL;
          goto __OUT;
      }
  
      new_topic->size = size;
      new_topic->name_len = name_len;
      strncpy(new_topic->name, name, name_len);
      new_topic->name[name_len] = '\0';
      new_topic->advertiser = lt_thread_self();
      
      ptr->next = new_topic;
      
  __OUT:
      lt_mutex_release(orb_nodes_lock);
      return (orb_topic_t)new_topic;
  }
  
  struct orb_topic_s *orb_topic_find(char *name)
  {
      struct orb_topic_s *topic_ptr = NULL;
      struct orb_topic_s *matched = NULL;
      
      int32_t  name_len = strlen((const char *)name);
  
      if(name_len > LT_MAX_OBJ_NAME_LEN){
          return NULL;
      }
      
      if(lt_mutex_take(orb_nodes_lock,1000) == LT_OK){
          topic_ptr = &orb_nodes;
          while(topic_ptr != NULL){
              if(topic_ptr->name_len == name_len){
                  if(strncmp((const char *)topic_ptr->name,(const char *)name,name_len) == 0){
                      matched      = topic_ptr;
                      break;
                  }
              }
              topic_ptr = topic_ptr->next;
          }
          lt_mutex_release(orb_nodes_lock);
      }
      return matched;
  }
  
  int orb_subscriber_init(struct orb_subscriber_s *subscriber,void *data_addr,uint32_t  size)
  {
      memset(subscriber,0x00,sizeof(struct orb_subscriber_s));
      
      subscriber->sem = lt_semaphore_create(1);
      if(subscriber->sem == NULL){
          return -1;
      }
      subscriber->thread = lt_thread_self();
      subscriber->next = NULL;
      subscriber->size = size;
      subscriber->data = data_addr;
      return 1;
  }
  
  int orb_topic_add_subcriber(struct orb_topic_s *topic, struct orb_subscriber_s *subscriber)
  {
      int ret = -1;
      
      struct orb_subscriber_s *sub_ptr;
      
      if(lt_mutex_take(topic->lock,1000) == LT_OK){
          if(topic->subscribers == NULL){
              topic->subscribers = subscriber;
              topic->subscriber_num = 1;
              ret = 1;
          }else{
              sub_ptr = topic->subscribers;
              while(sub_ptr->next != NULL){
                  /* we should check if current thread has subscribed already in here*/
                  sub_ptr = sub_ptr->next;
              }
              sub_ptr->next = subscriber;
              topic->subscriber_num++;
              ret = 1;
          }
          lt_mutex_release(topic->lock);
      }
      
      if(ret == 1){
          return orb_subscriber_init(subscriber,topic->data,topic->size);
      }
      
      return ret;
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
      orb_id_t new_id;
      struct orb_topic_s *topic;
      int name_len = strlen(name);
  
      if(name_len > LT_MAX_OBJ_NAME_LEN){
          return NULL;
      }
      
      new_id = lt_malloc(sizeof(struct orb_id_s));
      if(new_id == NULL){
          return NULL;
      }
      
      new_id->published  = false;
      strncpy(new_id->topic_name, name, name_len);
      new_id->topic_name[name_len] = '\0';
      
      topic = orb_topic_find(name);
      if(topic != NULL){
          if(orb_topic_add_subcriber(topic,&new_id->subscriber) > 0){
              new_id->published = true;
          }
      }
      
      return new_id;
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
          return -2;
      }
  
      lt_enter_critical();
      memcpy(tpc->data, buffer, size);
      subscriber = tpc->subscribers;
      tpc->updated_num++;
      lt_exit_critical();
      
      if(lt_mutex_take(tpc->lock,1000) == LT_OK){
          while(subscriber != NULL){
              lt_semaphore_release(subscriber->sem);
              subscriber = subscriber->next;
          }
          lt_mutex_release(tpc->lock);
      }else{
          return -3;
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
      struct orb_topic_s *topic;
      
      if(id == NULL){
          return -1;
      }
      
      if(id->published != true){
          topic = orb_topic_find(id->topic_name);
          if(topic != NULL){
              if(orb_topic_add_subcriber(topic,&id->subscriber) > 0){
                  if(topic->updated_num > 0){
                      lt_semaphore_release(id->subscriber.sem);
                  }
                  id->published = true;
              }
          }
      }
      
      if(size != id->subscriber.size){
          return -1;
      }
      
      if(lt_semaphore_wait(id->subscriber.sem,timeout) == LT_OK){
          if(buffer != NULL){
              lt_enter_critical();
              memcpy(buffer,id->subscriber.data,size);
              lt_exit_critical();
          }else{
              return -2;
          }
      }else{
          return -3;
      }
      
      return size;
  }
  
  
  int32_t orb_get_topic_info(int index,struct orb_topic_s *info,int size)
  {
      int i;
      struct orb_topic_s *ptr = &orb_nodes;
      struct orb_topic_s *dst = NULL;
      int ret = 0;
  
      if(index < 0){
          return -1;
      }
  
      if(size < sizeof(struct orb_topic_s)){
          return -2;
      }
  
      if(lt_mutex_take(orb_nodes_lock,1000) == LT_OK){
          i = 0;
          for (ptr = &orb_nodes; ptr != NULL; ptr = ptr->next, i++) {
              if (i == index) {
                  dst = ptr;
                  break;
              }
          }
  
          if(dst != NULL){
              memcpy(info,dst,sizeof(struct orb_topic_s));
              ret = sizeof(struct orb_topic_s);
          }else{
              ret = -3;
          }
  
          lt_mutex_release(orb_nodes_lock);
      }
  
      return ret;
  }