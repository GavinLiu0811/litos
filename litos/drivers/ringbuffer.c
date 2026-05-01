#include "ringbuffer.h"

// cppcheck-suppress misra-c2012-8.7
void ring_buffer_init(struct ring_buffer_s *buffer,char *mem,int size)
{
	buffer->head = 0;
	buffer->tail = 0;
	buffer->buffer = mem;
	buffer->size = size;
}

// cppcheck-suppress misra-c2012-8.7
int ring_buffer_put(struct ring_buffer_s *buffer,char *ch,int size)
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
int ring_buffer_get(struct ring_buffer_s *buffer,char *ch,int size)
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
int ring_buffer_length(struct ring_buffer_s *buffer)
{
	return buffer->head - buffer->tail;
}

// cppcheck-suppress misra-c2012-8.7
int ring_buffer_clear(struct ring_buffer_s *buffer)
{
	buffer->tail = 0;
	buffer->head = 0;
}
