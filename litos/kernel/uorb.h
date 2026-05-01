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
  
  /**
   * @brief ORB subscriber structure, representing a subscriber's connection to a topic
   */
  struct orb_subscriber_s
  {
      sem_t     sem;              /**< Semaphore used to signal data availability */
      tid_t     thread;           /**< Thread ID of the subscriber */
      uint32_t  size;             /**< Size of the data buffer */
      void     *data;             /**< Pointer to the data buffer */
      struct orb_subscriber_s *next; /**< Pointer to the next subscriber in the linked list */
  };	
  
  /**
   * @brief ORB topic structure, representing a published topic in the system
   */
  struct orb_topic_s
  {
      int8_t    name[LT_MAX_OBJ_NAME_LEN+1]; /**< Topic name string */
      int8_t    name_len;                     /**< Length of the topic name */
      uint32_t  size;                         /**< Size of the topic data */
      uint32_t  updated_num;                  /**< Number of times the topic has been updated */
      uint32_t  subscriber_num;               /**< Number of subscribers attached to this topic */
      tid_t     advertiser;                   /**< Thread ID of the advertiser (publisher) */
      void     *data;                         /**< Pointer to the topic data buffer */
      struct    orb_subscriber_s *subscribers; /**< Linked list of subscribers */
      mutex_t   lock;                         /**< Mutex for thread-safe access */
      struct    orb_topic_s *next;            /**< Pointer to the next topic in the linked list */
  };
  
  /**
   * @brief ORB ID structure, representing a subscription connection
   */
  struct orb_id_s{
      struct orb_subscriber_s subscriber;                /**< Embedded subscriber instance */
      int8_t topic_name[LT_MAX_OBJ_NAME_LEN+1];         /**< Name of the subscribed topic */
      bool   published;                                  /**< Whether the topic has been published yet */
  };
  

  
  typedef struct orb_topic_s*       orb_topic_t; /**< Type: pointer to an ORB topic */
  typedef struct orb_id_s*          orb_id_t;    /**< Type: pointer to an ORB subscription ID */
  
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
    * @name   orb_get_topic_info
    * @brief  get topic information by index
    * @param  index : index of the topic in the topic list
    * @param  *info : pointer to the output topic info structure
    * @param  size  : size of the info buffer
    * @retval size of copied topic info on success, negative error code on failure
    */
  int32_t orb_get_topic_info(int index,struct orb_topic_s *info,int size);

  /**
    * @name   orb_topic_find
    * @brief  find a topic by name
    * @param  *name : name of the topic to find
    * @retval pointer to the found topic, NULL if not found
    */
  struct orb_topic_s *orb_topic_find(char *name);

  /**
    * @name   orb_subscriber_init
    * @brief  initialize a subscriber structure
    * @param  *subscriber : pointer to the subscriber structure to initialize
    * @param  *data_addr  : address of the data buffer
    * @param  size        : size of the data buffer
    * @retval 1 on success, -1 on failure
    */
  int orb_subscriber_init(struct orb_subscriber_s *subscriber, void *data_addr, uint32_t size);

  /**
    * @name   orb_topic_add_subcriber
    * @brief  add a subscriber to a topic's subscriber list
    * @param  *topic      : pointer to the topic
    * @param  *subscriber : pointer to the subscriber to add
    * @retval 1 on success, -1 on failure
    */
  int orb_topic_add_subcriber(struct orb_topic_s *topic, struct orb_subscriber_s *subscriber);

  #ifdef __cplusplus
  }
  #endif
  
  #endif
  