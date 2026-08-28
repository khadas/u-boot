/* SPDX-License-Identifier: (GPL-2.0+ OR MIT) */
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#ifndef MEMCPY_FAST_H
#define MEMCPY_FAST_H

void memcpy_libc(void *dst, void *src, int len);
void memcpy_arm(void *dst, void *src, int len);
void memcpy_a(void *dst, void *src, int len);
void memcpy_n(void *dst, void *src, int len);
void memcpy_pld(void *dst, void *src, int len);
void memcpy_pld4(void *dst, void *src, int len);
void memcpy_pld_512(void *dst, void *src, int len);
void test_memwrite(void *dst, void *data, int len);
void test_memread(void *src, int len);
void test_memread_simple(void *src, int len);
char *_memcpy(char *dst, const char *src, unsigned int size);

#endif // MEMCPY_FAST_H
