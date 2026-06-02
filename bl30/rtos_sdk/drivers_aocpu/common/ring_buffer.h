/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

/*
 * Ring Buffer Implementation
 *
 * Key Design Principles:
 * ----------------------
 * 1. Head and Tail Pointers:
 *    - head: Points to the first available data byte
 *    - tail: Points to the first available free space byte
 *
 * 2. Buffer State Detection:
 *    - Empty: head == tail && len == 0
 *    - Full:  head == tail && len == size
 *
 * 3. Pointer Wrapping:
 *    - When head >= size: head %= size
 *    - When tail >= size: tail %= size
 */

#ifndef __RING_BUFFER_H__
#define __RING_BUFFER_H__

#include "soc.h"

#ifndef BIT
#define BIT(nr)                  (1 << (nr))
#endif

#define BL30MSG_LOCAL_BUF_BASE configBL30_LOG_ADDR
#define BL30MSG_LOCAL_BUF_SIZE configBL30_LOG_SIZE
#define BL30MSG_AXISRAM_BUF_BASE configBL30_LOG_BUFFER_START
#define BL30MSG_AXISRAM_BUF_SIZE configBL30_LOG_BUFFER_LEN

#define MAGIC  0x11223344
#define BL30_LOG_INITFLAG   0x54494e49  /*INIT*/
#define BL30_LOG_VER        0x1
#define MBOX_BL30_LOG_COPY_DONE 0x1

#ifndef NULL
#define NULL   ((void *)0)
#endif

#define RISC_V_CPU    0
#define ARM_CPU       1

/*
 * 1) req is used for request lock
 * 2) turn is flag for who should own the lock when they request at same time.
 */
struct amp_lock {
	volatile int turn;
	volatile int req[2];
};

#define MESSAGE_ALIGN_SIZE   4

struct ring_buffer {
	unsigned int magic;      // magic number
	unsigned int ver;
	unsigned int inited;
#define LOG_MESSAGE_WRITE   BIT(0)
#define LOG_MESSAGE_READ    BIT(1)
#define LOG_MESSAGE_SECOND_READ    BIT(2)
	unsigned int mode;
	struct amp_lock lock;    // exclusive lock (implement future)
	unsigned int size;       // total size of ring buffer data
	unsigned int head;       // for read data offset, arm(kernel) maintain, kernel move it
	unsigned int tail;       // for write data offset, risc-v maintain it
	unsigned int len;        // available log data in ring buffer
	unsigned int len_b;      // available log data for second read
	char data[4];             // log buffer payload start
};

#define LOG_MESSAGE_HEADER          0x11121314
#define MESSAGE_MIN_SIZE            (13)

#define READ_MSG_STATE_IN_PROGRESS  0
#define READ_MSG_STATE_BEGIN        BIT(0)
#define READ_MSG_STATE_END          BIT(1)

int initial_ring_buffer(unsigned char *buffer, unsigned int size);
unsigned int read_ring_buffer(unsigned int *timer, unsigned char *buffer,
		unsigned int size, unsigned int *msg_state);
unsigned int write_ring_buffer(unsigned char *buffer, unsigned int size);
void reset_ring_buffer(void);
void copy_ringbuffer_to_sram(unsigned char *buffer, unsigned int size);
void bl30_init_log_buffer(void);
void dump_loop_buf_log(void);
#endif
