/** ******************************************************************************
  * @file    uorb.h                                                              *
  * @author  Gavin Liu                                                           *
  * @version V1.1.1                                                              *
  * @date    28-Nov-2014                                                         *
  * @brief   Hearder file for micro object request broker                        *
  *                                                                              *
  * ChangeLog: 1. create file                      @ 28-Nov-2014 by Gavin Liu    *
  *            2. porting to Litos                 @ 19-Aug-2017 by Gavin Liu    *
  *            2. fix init issue                   @ 15-Apr-2025 by Gavin Liu    *
  *                                                                              *
  ********************************************************************************
  *                                                                              *
  ********************************************************************************/

  #ifndef _UORB_H_
  #define _UORB_H_
  
  #include "litos.h"
  #include <stdbool.h>
  
  #ifdef __cplusplus
  extern "C" {
  #endif
  
  struct orb_subscriber_s
  {
      sem_t     sem;              
      tid_t     thread;
      uint32_t  size;
      void     *data;
      struct orb_subscriber_s *next;
  };	
  
  struct orb_topic_s
  {
      int8_t    name[LT_MAX_OBJ_NAME_LEN+1];
      int8_t    name_len;
      uint32_t  size;
      uint32_t  updated_num;
      uint32_t  subscriber_num;
      tid_t     advertiser;
      void     *data;
      struct    orb_subscriber_s *subscribers;
      mutex_t   lock;
      struct    orb_topic_s *next;
  };
  
  struct orb_id_s{
      struct orb_subscriber_s subscriber;
      int8_t topic_name[LT_MAX_OBJ_NAME_LEN+1];
      bool   published;
  };
  
  typedef struct orb_topic_s*       orb_topic_t;
  typedef struct orb_id_s*          orb_id_t;
  
  /**
    * @name   orb_init
    * @brief  initialize orb 
    * @param  none
    * @retval 0 means ok, -1 means failed.
    */
  int32_t  orb_init(void);
  
  /**
    * @name   orb_advertise
    * @brief  advertise a orb topic
    * @param  *name: name of topic
    *          size: size of topic data
    * @retval the pointer to advertised topic, NULL means failed.
    */
  orb_topic_t orb_advertise(char *name,int32_t size);
  
  /**
    * @name   orb_publish
    * @brief  publish new data to a orb topic
    * @param   topic    : the pointer to advertised topic
    *         *buffer   : the pointer to data need to be published.
    *          size     : size of data need to be published.
    * @retval size of data published, -1 means failed.
    */
  int32_t   orb_publish(orb_topic_t topic,void *buffer,int size);
  
    
  /**
    * @name   orb_subscribe
    * @brief  subscribe a orb topic, if thr target topic is not advertised, you will get an uninited empty id. 
    *         The id will be inited when you call orb_copy after the topic is advertised.
    * @param  *name: name of topic
    *         
    * @retval the pointer to connection id between subscribed topic and self, NULL means failed.
    */
  orb_id_t  orb_subscribe(char *name);
  
  /**
    * @name   orb_copy
    * @brief  copy a data after a orb topic is updated 
    * @param      *id      : the pointer to connection id between subscribed topic and self.
    *              buffer  : the pointer to data need to be published.
    *              timeout : maximum waiting time when topic is not updated,0 means no waiting.
    * @retval the operation status, RT_EOK on OK, -RT_ERROR on error
    */
  int32_t   orb_copy(orb_id_t id,void *buffer,int size,int timeout);
  
  
  /**
    * @name   orb_copy
    * @brief  copy a data after a orb topic is updated 
    * @param      *id      : the pointer to connection id between subscribed topic and self.
    *              buffer  : the pointer to data need to be published.
    *              timeout : maximum waiting time when topic is not updated,0 means no waiting.
    * @retval the operation status, RT_EOK on OK, -RT_ERROR on error
    */
  int32_t orb_get_topic_info(int index,struct orb_topic_s *info,int size);
  struct orb_topic_s *orb_topic_find(char *name);
  int orb_subscriber_init(struct orb_subscriber_s *subscriber, void *data_addr, uint32_t size);
  int orb_topic_add_subcriber(struct orb_topic_s *topic, struct orb_subscriber_s *subscriber);

  #ifdef __cplusplus
  }
  #endif
  
  #endif
  