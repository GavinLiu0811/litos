/**
 * @file          ringbuffer.c
 * @author        Gavin Liu
 * @version       v0.1
 * @brief         Generic ring buffer implementation.
 *                A simple fixed-size circular buffer with put/get/length/clear
 *                operations. Uses absolute counter indices (head/tail) modulo
 *                buffer size to avoid complex wrap-around logic.
 *
 * Change Logs:
 * Date           Author       Notes
 * 2016-05-22     Gavin Liu    release
 */

#include "ringbuffer.h"

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief Initialize a ring buffer
 *
 * Sets head/tail to 0 and stores the pointer to the external buffer memory.
 *
 * @param buffer Pointer to the ring buffer structure
 * @param mem    Pointer to pre-allocated memory for the ring buffer
 * @param size   Size of the buffer memory in bytes
 */
void ring_buffer_init(struct ring_buffer_s *buffer, char *mem, int size)
{
	buffer->head = 0;
	buffer->tail = 0;
	buffer->buffer = mem;
	buffer->size = size;
}

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief Write data into the ring buffer
 *
 * Appends data at the head index. Rejects the write if the buffer
 * does not have enough free space. Periodically wraps head/tail
 * to prevent the absolute counter from growing unbounded.
 *
 * @param buffer Pointer to the ring buffer
 * @param ch     Data bytes to write
 * @param size   Number of bytes to write
 *
 * @return Number of bytes written (0 if not enough space)
 */
int ring_buffer_put(struct ring_buffer_s *buffer, char *ch, int size)
{
	int i;
	int ret;
	int buffer_size = buffer->head - buffer->tail;

    if((buffer->size < 1) || (size > (buffer->size - buffer_size))){
        ret = 0;
    } else {
		for(i = 0; i < size; i++){
			buffer->buffer[buffer->head % buffer->size] = ch[i];
			buffer->head++;
		}
		if(buffer->head > 104857600){
			buffer->head -= 104857600;
			buffer->tail -= 104857600;
		}
		ret = i;
	}
	return ret;
}

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief Read data from the ring buffer
 *
 * Reads up to 'size' bytes from the tail of the buffer.
 * If the buffer appears corrupted (head < tail), resets it.
 *
 * @param buffer Pointer to the ring buffer
 * @param ch     Output buffer for the read data
 * @param size   Maximum number of bytes to read
 *
 * @return Number of bytes read, -1 if buffer is corrupted
 */
int ring_buffer_get(struct ring_buffer_s *buffer, char *ch, int size)
{
	int i;
	int ret;
	int buffer_size = buffer->head - buffer->tail;
	int get_size;
	
	if(buffer_size < 0){
		buffer->head = 0;
		buffer->tail = 0;
		ret = -1;
	} else {
		get_size = (buffer_size > size) ? size : buffer_size;
		
		for(i = 0; i < get_size; i++){
			ch[i] = buffer->buffer[buffer->tail % buffer->size];
			buffer->tail++;
		}
		
		ret = get_size;
	}
	return ret;
}

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief Get the current amount of data in the ring buffer
 *
 * @param buffer Pointer to the ring buffer
 *
 * @return Number of bytes available to read (head - tail)
 */
int ring_buffer_length(struct ring_buffer_s *buffer)
{
	return buffer->head - buffer->tail;
}

// cppcheck-suppress misra-c2012-8.7
/**
 * @brief Clear the ring buffer
 *
 * Resets both head and tail pointers to 0, effectively
 * discarding all data in the buffer.
 *
 * @param buffer Pointer to the ring buffer
 *
 * @return 0 on success
 */
int ring_buffer_clear(struct ring_buffer_s *buffer)
{
	buffer->tail = 0;
	buffer->head = 0;
}
