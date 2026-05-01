/**
 * @file          ringbuffer.h
 * @author        Gavin Liu
 * @version       v0.1
 * @brief         Generic ring buffer implementation for litos RTOS.
 *                Provides a simple fixed-size circular buffer with
 *                put/get/length/clear operations. Not thread-safe;
 *                caller must provide synchronization when used from
 *                multiple contexts.
 *
 * Change Logs:
 * Date           Author       Notes
 * 2016-05-22     Gavin Liu    release
 */

#ifndef RINGBUFFER_H_
#define RINGBUFFER_H_

/**
 * @brief Ring buffer structure
 *
 * A fixed-size circular buffer. The head pointer advances on put,
 * the tail pointer advances on get. When the difference between
 * head and tail reaches the buffer size, the buffer is full.
 * The head and tail indices are absolute counters; modulo by size
 * gives the actual array index.
 */
struct ring_buffer_s
{
    int            inited; /**< initialization flag (0 = not initialized) */
	volatile int   head;   /**< Index to the head [IN] index in the buffer */
	volatile int   tail;   /**< Index to the tail [OUT] index in the buffer */
	int            size;   /**< The allocated size of the buffer */
	char          *buffer; /**< Pointer to the allocated buffer memory */
};

/**
 * @brief Initialize a ring buffer
 *
 * @param buffer Pointer to the ring buffer structure
 * @param mem    Pointer to pre-allocated memory for the buffer
 * @param size   Size of the buffer memory in bytes
 */
void ring_buffer_init(struct ring_buffer_s *buffer, char *mem, int size);

/**
 * @brief Write data into the ring buffer (producer side)
 *
 * @param buffer Pointer to the ring buffer
 * @param ch     Data to write
 * @param size   Number of bytes to write
 *
 * @return Number of bytes written, 0 if not enough space
 */
int  ring_buffer_put(struct ring_buffer_s *buffer, char *ch, int size);

/**
 * @brief Read data from the ring buffer (consumer side)
 *
 * @param buffer Pointer to the ring buffer
 * @param ch     Output buffer for read data
 * @param size   Maximum number of bytes to read
 *
 * @return Number of bytes read, -1 if buffer is corrupted
 */
int  ring_buffer_get(struct ring_buffer_s *buffer, char *ch, int size);

/**
 * @brief Get the current amount of data in the ring buffer
 *
 * @param buffer Pointer to the ring buffer
 *
 * @return Number of bytes available to read
 */
int  ring_buffer_length(struct ring_buffer_s *buffer);

/**
 * @brief Clear all data in the ring buffer
 *
 * Resets both head and tail pointers to 0.
 *
 * @param buffer Pointer to the ring buffer
 *
 * @return 0 on success
 */
int  ring_buffer_clear(struct ring_buffer_s *buffer);


#endif
