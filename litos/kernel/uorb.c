/**
  ******************************************************************************
  * @file    uorb.c                                                             *
  * @author  Gavin Liu                                                          *
  * @version V1.1.1                                                             *
  * @date    28-Nov-2014                                                        *
  * @brief   implementation of micro object request broker                      *
  *                                                                             *
  * ChangeLog: 1. create file                      @ 28-Nov-2014 by Gavin Liu   *
  *            2. porting to Litos                 @ 19-Aug-2017 by Gavin Liu   *
  *            3. fix init issue                   @ 15-Apr-2025 by Gavin Liu   *
  *                                                                             *
  *******************************************************************************
  *                                                                             *
  *******************************************************************************/

#include "uorb.h"
#include "string.h"

/* Forward declarations for extern linkage compliance (MISRA 8.4) */
extern struct orb_topic_s orb_nodes;
extern mutex_t orb_nodes_lock;

/** @brief Head of the ORB topic linked list */
struct orb_topic_s orb_nodes;
/** @brief Mutex protecting the ORB topic list */
mutex_t orb_nodes_lock;

/**
  * @name   orb_init
  * @brief  initialize orb
  * @param  none
  * @retval 0 means ok, -1 means failed.
  */

extern int32_t orb_init(void)
{
    int32_t ret = 0;

    orb_nodes_lock = lt_mutex_create();
    if (orb_nodes_lock == NULL) {
        ret = -1;
    } else {
        (void)memset(&orb_nodes, 0x00, sizeof(orb_nodes));
        (void)memcpy(orb_nodes.name, "head", (size_t)5U);
        ret = 0;
    }
    return ret;
}

/**
  * @name   orb_advertise
  * @brief  advertise a orb topic
  * @param  *name: name of topic
  *          size: size of topic data
  * @retval the pointer to advertised topic, NULL means failed.
  */

extern orb_topic_t orb_advertise(char *name, int32_t size)
{
    struct orb_topic_s *ptr = &orb_nodes;
    struct orb_topic_s *new_topic = NULL;
    int32_t name_len = (int32_t)strlen((const char *)name);
    bool found = false;

    if (name_len <= LT_MAX_OBJ_NAME_LEN) {
        if (lt_mutex_take(orb_nodes_lock, 1000U) == LT_OK) {
            /* find existing topic */
            while (ptr->next != NULL) {
                if (ptr->name_len == name_len) {
                    if (strncmp((const char *)ptr->name, (const char *)name, (size_t)name_len) == 0) {
                        /* topic is existing, return existing topic */
                        new_topic = ptr;
                        found = true;
                        break;
                    }
                }
                ptr = ptr->next;
            }

            if (found == false) {
                /* cppcheck-suppress misra-c2012-11.5 */
                new_topic = (struct orb_topic_s *)lt_malloc(sizeof(struct orb_topic_s));
                if (new_topic != NULL) {
                    (void)memset(new_topic, 0x00, sizeof(struct orb_topic_s));

                    new_topic->lock = lt_mutex_create();
                    if (new_topic->lock == NULL) {
                        /* failed to create mutex */
                        lt_free(new_topic);
                        new_topic = NULL;
                    } else {
                        new_topic->data = lt_malloc((size_t)size);
                        if (new_topic->data == NULL) {
                            /* out of memory */
                            lt_free(new_topic);
                            new_topic = NULL;
                        } else {
                            new_topic->size = (uint32_t)size;
                            new_topic->name_len = name_len;
                            (void)strncpy(new_topic->name, name, (size_t)name_len);
                            new_topic->name[name_len] = '\0';
                            new_topic->advertiser = lt_thread_self();

                            ptr->next = new_topic;
                        }
                    }
                }
            }
            (void)lt_mutex_release(orb_nodes_lock);
        }
    }
    return (orb_topic_t)new_topic;
}

/**
  * @name   orb_topic_find
  * @brief  find a topic by name
  * @param  *name: name of the topic to find
  * @retval pointer to the found topic, NULL if not found
  */
extern struct orb_topic_s *orb_topic_find(char *name)
{
    struct orb_topic_s *topic_ptr = NULL;
    struct orb_topic_s *matched = NULL;
    int32_t name_len = (int32_t)strlen((const char *)name);

    if (name_len <= LT_MAX_OBJ_NAME_LEN) {
        if (lt_mutex_take(orb_nodes_lock, 1000U) == LT_OK) {
            topic_ptr = &orb_nodes;
            while (topic_ptr != NULL) {
                if (topic_ptr->name_len == name_len) {
                    if (strncmp((const char *)topic_ptr->name, (const char *)name, (size_t)name_len) == 0) {
                        matched = topic_ptr;
                        break;
                    }
                }
                topic_ptr = topic_ptr->next;
            }
            (void)lt_mutex_release(orb_nodes_lock);
        }
    }
    return matched;
}

/**
  * @name   orb_subscriber_init
  * @brief  initialize a subscriber structure
  * @param  *subscriber: pointer to the subscriber structure to initialize
  * @param  *data_addr : address of the data buffer
  * @param  size       : size of the data buffer
  * @retval 1 on success, -1 on failure
  */
extern int orb_subscriber_init(struct orb_subscriber_s *subscriber, void *data_addr, uint32_t size)
{
    int ret;

    (void)memset(subscriber, 0x00, sizeof(struct orb_subscriber_s));

    subscriber->sem = lt_semaphore_create(1);
    if (subscriber->sem == NULL) {
        ret = -1;
    } else {
        subscriber->thread = lt_thread_self();
        subscriber->next = NULL;
        subscriber->size = size;
        subscriber->data = data_addr;
        ret = 1;
    }
    return ret;
}

/**
  * @name   orb_topic_add_subcriber
  * @brief  add a subscriber to a topic's subscriber list
  * @param  *topic     : pointer to the topic
  * @param  *subscriber: pointer to the subscriber to add
  * @retval 1 on success, -1 on failure
  */
extern int orb_topic_add_subcriber(struct orb_topic_s *topic, struct orb_subscriber_s *subscriber)
{
    int ret = -1;
    struct orb_subscriber_s *sub_ptr;

    if (lt_mutex_take(topic->lock, 1000U) == LT_OK) {
        if (topic->subscribers == NULL) {
            topic->subscribers = subscriber;
            topic->subscriber_num = 1U;
            ret = 1;
        } else {
            sub_ptr = topic->subscribers;
            while (sub_ptr->next != NULL) {
                /* we should check if current thread has subscribed already in here */
                sub_ptr = sub_ptr->next;
            }
            sub_ptr->next = subscriber;
            topic->subscriber_num = topic->subscriber_num + 1U;
            ret = 1;
        }
        (void)lt_mutex_release(topic->lock);
    }

    if (ret == 1) {
        ret = orb_subscriber_init(subscriber, topic->data, topic->size);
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

extern orb_id_t orb_subscribe(char *name)
{
    orb_id_t new_id = NULL;
    struct orb_topic_s *topic;
    int name_len = (int)strlen(name);

    if (name_len <= LT_MAX_OBJ_NAME_LEN) {
        /* cppcheck-suppress misra-c2012-11.5 */
        new_id = (orb_id_t)lt_malloc((size_t)sizeof(struct orb_id_s));
        if (new_id != NULL) {
            new_id->published = false;
            (void)strncpy(new_id->topic_name, name, (size_t)name_len);
            new_id->topic_name[name_len] = '\0';

            topic = orb_topic_find(name);
            if (topic != NULL) {
                if (orb_topic_add_subcriber(topic, &new_id->subscriber) > 0) {
                    new_id->published = true;
                }
            }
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

extern int32_t orb_publish(orb_topic_t topic, void *buffer, int size)
{
    struct orb_topic_s *tpc = (struct orb_topic_s *)topic;
    struct orb_subscriber_s *subscriber = NULL;
    int32_t ret;

    if (tpc == NULL) {
        ret = -1;
    } else if (tpc->size != (uint32_t)size) {
        ret = -2;
    } else {
        lt_enter_critical();
        (void)memcpy(tpc->data, buffer, (size_t)size);
        subscriber = tpc->subscribers;
        tpc->updated_num = tpc->updated_num + 1U;
        lt_exit_critical();

        if (lt_mutex_take(tpc->lock, 1000U) == LT_OK) {
            while (subscriber != NULL) {
                (void)lt_semaphore_release(subscriber->sem);
                subscriber = subscriber->next;
            }
            (void)lt_mutex_release(tpc->lock);
            ret = 0;
        } else {
            ret = -3;
        }
    }
    return ret;
}


/**
  * @name   orb_copy
  * @brief  copy a data after a orb topic is updated
  * @param      *id      : the pointer to connection id between subscribed topic and self.
  *              buffer  : the pointer to data need to be published.
  *              timeout : maximum waiting time when topic is not updated,0 means no waiting.
  * @retval the operation status, size of data when updated, 0 when unupdated, -1 when error.
  */
extern int32_t orb_copy(orb_id_t id, void *buffer, int size, int timeout)
{
    struct orb_topic_s *topic;
    int32_t ret;

    if (id == NULL) {
        ret = -1;
    } else {
        if (id->published != true) {
            topic = orb_topic_find(id->topic_name);
            if (topic != NULL) {
                if (orb_topic_add_subcriber(topic, &id->subscriber) > 0) {
                    if (topic->updated_num > 0U) {
                        (void)lt_semaphore_release(id->subscriber.sem);
                    }
                    id->published = true;
                }
            }
        }

        if (size != (int)id->subscriber.size) {
            ret = -1;
        } else if (lt_semaphore_wait(id->subscriber.sem, (uint32_t)timeout) == LT_OK) {
            if (buffer != NULL) {
                lt_enter_critical();
                (void)memcpy(buffer, id->subscriber.data, (size_t)size);
                lt_exit_critical();
                ret = size;
            } else {
                ret = -2;
            }
        } else {
            ret = -3;
        }
    }
    return ret;
}


/**
  * @name   orb_get_topic_info
  * @brief  get topic information by index
  * @param  index: index of the topic in the topic list
  * @param  *info: pointer to the output topic info structure
  * @param  size : size of the info buffer in bytes
  * @retval size of data copied on success, negative error code on failure
  */
extern int32_t orb_get_topic_info(int index, struct orb_topic_s *info, int size)
{
    struct orb_topic_s *ptr = &orb_nodes;
    struct orb_topic_s *dst = NULL;
    int32_t ret = 0;
    int i;

    if (index < 0) {
        ret = -1;
    } else if (size < (int)sizeof(struct orb_topic_s)) {
        ret = -2;
    } else if (lt_mutex_take(orb_nodes_lock, 1000U) == LT_OK) {
        i = 0;
        for (ptr = &orb_nodes; ptr != NULL; ptr = ptr->next) {
            if (i == index) {
                dst = ptr;
                break;
            }
            i = i + 1;
        }

        if (dst != NULL) {
            (void)memcpy(info, dst, sizeof(struct orb_topic_s));
            ret = (int32_t)sizeof(struct orb_topic_s);
        } else {
            ret = -3;
        }

        (void)lt_mutex_release(orb_nodes_lock);
    } else {
        /* mutex take failed */
    }
    return ret;
}
