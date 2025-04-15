// SPDX-License-Identifier: GPL-2.0
/*
 * Linux userspace mutex implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#include <pthread.h>
#include "rc_mutex.h"
#include "rc_malloc.h"

rc_s32 rc_mutex_init(struct rc_mutex *mutex)
{
    pthread_mutex_t *p = NULL;

    if (mutex == NULL)
        return -1;

    p = rc_malloc_check(sizeof(*p), err_mem);
    pthread_mutex_init(p, NULL);
    mutex->mutex = (void *)p;

    return 0;
err_mem:
    return -1;
}

void rc_mutex_deinit(struct rc_mutex *mutex)
{
    if (mutex == NULL || mutex->mutex == NULL)
        return;

    pthread_mutex_destroy((pthread_mutex_t *)mutex->mutex);

    rc_free(mutex->mutex);
    mutex->mutex = NULL;
}

rc_s32 rc_mutex_lock(struct rc_mutex *mutex)
{
    return pthread_mutex_lock((pthread_mutex_t *)mutex->mutex);
}

rc_s32 rc_mutex_lock_interruptible(struct rc_mutex *mutex)
{
    return pthread_mutex_lock((pthread_mutex_t *)mutex->mutex);
}

rc_s32 rc_mutex_trylock(struct rc_mutex *mutex)
{
#ifdef CONFIG_ENABLE_PTHREAD
    return pthread_mutex_trylock((pthread_mutex_t *)mutex->mutex);
#else
    return pthread_mutex_lock((pthread_mutex_t *)mutex->mutex);
#endif
}

rc_s32 rc_mutex_unlock(struct rc_mutex *mutex)
{
    return pthread_mutex_unlock((pthread_mutex_t *)mutex->mutex);
}
