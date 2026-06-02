/*
 * Copyright (c) 2025-2026 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <sys/lock.h>
#include <sys/cdefs.h>
#include <FreeRTOS.h>
#include <semphr.h>

struct __lock {
   SemaphoreHandle_t mut_handle;
};

struct __lock __lock___libc_recursive_mutex;

__attribute__((constructor))  static void libc_lock_init(void)
{
#ifdef CONFIG_LIBC_PICO_ALLOCATOR
    /* It is need use static to init mutex,or lead to recursive call lock in malloc in create mutex */
    static StaticSemaphore_t xMutexBuffer;
    if (__lock___libc_recursive_mutex.mut_handle == NULL)
        __lock___libc_recursive_mutex.mut_handle = xSemaphoreCreateRecursiveMutexStatic(&xMutexBuffer);
#else
    __lock___libc_recursive_mutex.mut_handle = xSemaphoreCreateRecursiveMutex();
#endif
}

void __retarget_lock_init(_LOCK_T *lock)
{
    (*lock)->mut_handle = xSemaphoreCreateMutex();
}

void __retarget_lock_init_recursive(_LOCK_T *lock)
{
    (*lock)->mut_handle = xSemaphoreCreateRecursiveMutex();
}

void __retarget_lock_close(_LOCK_T lock)
{
    vSemaphoreDelete(lock->mut_handle);
}

void __retarget_lock_close_recursive(_LOCK_T lock)
{
    vSemaphoreDelete(lock->mut_handle);
}

void __retarget_lock_acquire(_LOCK_T lock)
{
   xSemaphoreTake(lock->mut_handle, portMAX_DELAY);
}

void __retarget_lock_acquire_recursive(_LOCK_T lock)
{
    xSemaphoreTakeRecursive(lock->mut_handle, portMAX_DELAY);
}

void __retarget_lock_release(_LOCK_T lock)
{
    xSemaphoreGive(lock->mut_handle);
}

void __retarget_lock_release_recursive(_LOCK_T lock)
{
    xSemaphoreGiveRecursive(lock->mut_handle);
}

