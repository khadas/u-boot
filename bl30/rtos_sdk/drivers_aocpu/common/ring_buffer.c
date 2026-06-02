/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "FreeRTOS.h"
#include "task.h"
#include "ring_buffer.h"
#include "lscript.h"
#include <string.h>
// #define LOCK 1

static struct ring_buffer *g_rb;

/*log message timer*/
#define LOG_MSG_TIMER	SYSCTRL_TIMERE

static int amp_lock_init(struct amp_lock *lock)
{
	//memset(lock,0,sizeof(struct amp_lock));
	lock->turn = 0;
	lock->req[0] = 0;
	lock->req[1] = 0;
	return 0;
}

static struct ring_buffer *init_ring_buffer(unsigned char *buffer, unsigned int size)
{
	struct ring_buffer *b = (struct ring_buffer *)buffer;

	if (!b || size < sizeof(struct ring_buffer))
		return NULL;
	if (b->magic == MAGIC)
		return b;

	b->magic = MAGIC;
	b->inited = BL30_LOG_INITFLAG;
	b->ver = BL30_LOG_VER;
	b->size = size - sizeof(struct ring_buffer) + 4;
	b->head = 0;
	b->tail = 0;
	b->len  = 0;
	b->len_b  = 0;
	b->mode = 0;
	amp_lock_init(&b->lock);
	return b;
}

/*
 * buffer: entire loop buffer start address
 * size  : loop buffer size
 * return: 0: successful, -1: fail
 */
int initial_ring_buffer(unsigned char *buffer, unsigned int size)
{
	g_rb = init_ring_buffer(buffer, size);

	if (g_rb)
		return 0;
	return -1;
}

static unsigned int __write_ring_buffer(struct ring_buffer *rb,
	unsigned char *buffer, unsigned int size)
{
	unsigned int count, wlen;
	unsigned int timer;
	unsigned int msg_header;
	unsigned char *p;
	static unsigned int *message_len;

	if (!rb || rb->magic != MAGIC)
		return 0;
	if (size == 0)
		return 0;

	count = 0;

	/*rb->mode LOG_MESSAGE_WRITE bit is 0 to write header*/
	if ((rb->mode & LOG_MESSAGE_WRITE) != LOG_MESSAGE_WRITE) {
		/* a message format:
		 * LOG_MESSAGE_HEADER(4bytes) + time(4bytes) + message len(4bytes) + message
		 * note: message end with '\n'
		 */
		 /*write message header to loop buffer, it indicate a message start*/
		msg_header = LOG_MESSAGE_HEADER;
		p = (unsigned char *)&msg_header;
		wlen = 4;
		rb->len += wlen;
		while (wlen--) {
			rb->data[rb->tail++] = p[count++];
			rb->tail %= rb->size;
		}

		/*write time of a message */
		/*if LOG_MSG_TIMER is optimized that can not get time, use volatile*/
		timer = *(unsigned int *)(unsigned long)LOG_MSG_TIMER;
		p = (unsigned char *)&timer;
		wlen = 4;
		rb->len += wlen;
		count = 0;
		while (wlen--) {
			rb->data[rb->tail++] = p[count++];
			rb->tail %= rb->size;
		}

		/*reserver message len space*/
		message_len = (unsigned int *)&rb->data[rb->tail];
		*message_len = 0;
		rb->tail += 4;
		rb->tail %= rb->size;
		rb->len += 4;
		/*write a message until message ends with '\n' in buffer,
		 *the middle '\n' in the buffer does not act as an end marker
		 */
		rb->mode |= LOG_MESSAGE_WRITE;
	}
	if (!message_len) {
		/*it should never be here, if come here, it have an error*/
		goto err;
	}
	wlen = size;
	rb->len += wlen;
	(*message_len) += wlen;
	count = 0;
	while (wlen--) {
		rb->data[rb->tail++] = buffer[count++];
		rb->tail %= rb->size;
	}
	/*'\n' is message end, message size MESSAGE_ALIGN_SIZE size align */
	if (buffer[size - 1] == '\n') {
		unsigned int save_tail;

		save_tail = rb->tail;
		rb->tail += (MESSAGE_ALIGN_SIZE - 1);
		rb->tail = (rb->tail >> 2) << 2;
		save_tail = rb->tail - save_tail;
		rb->tail %= rb->size;
		rb->len += save_tail;
		rb->mode &= ~(LOG_MESSAGE_WRITE);
		message_len = NULL;
	}

	/* New data will overwrite the old data */
	if (rb->len > rb->size) {
		rb->head = rb->tail;
		rb->len = rb->size;
	}

	return count;
err:
	return 0;
}

unsigned int write_ring_buffer(unsigned char *buffer, unsigned int size)
{
	return __write_ring_buffer(g_rb, buffer, size);
}

static void __reset_ring_buffer(struct ring_buffer *rb)
{
	if (!rb || rb->magic != MAGIC)
		return;

	rb->head = 0;
	rb->tail = 0;
	rb->len  = 0;
	amp_lock_init(&rb->lock);
}

void reset_ring_buffer(void)
{
	__reset_ring_buffer(g_rb);
}

void copy_ringbuffer_to_sram(unsigned char *buffer, unsigned int size)
{
	struct ring_buffer *rb = (struct ring_buffer *)buffer;

	if (!rb || rb->magic != MAGIC)
		return;

	configASSERT(size <= BL30MSG_AXISRAM_BUF_SIZE);
	rb->len_b = rb->len;
	memcpy((void *)BL30MSG_AXISRAM_BUF_BASE, rb, size);
}

void bl30_init_log_buffer(void)
{
	uint8_t *const rb_base = (uint8_t *)BL30MSG_LOCAL_BUF_BASE;
	const uint32_t rb_size = BL30MSG_LOCAL_BUF_SIZE;

	copy_ringbuffer_to_sram(rb_base, rb_size);

	if (initial_ring_buffer(rb_base, rb_size) == 0)
		printf("bl30 log buffer initialized\n");
}
