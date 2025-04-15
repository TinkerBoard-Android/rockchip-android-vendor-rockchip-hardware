// SPDX-License-Identifier: GPL-2.0
/*
 * Linux userspace semaphore system implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#include <time.h>
#include <semaphore.h>
#include "rc_sem.h"
#include "rc_malloc.h"

rc_s32 rc_sem_init(struct rc_sem *sem, rc_s32 val)
{
    sem_t *p;

    if (sem == NULL)
        return -1;

    p = rc_malloc_check(sizeof(*p), err_mem);
    sem_init(p, 0, val);
    sem->sem = (void *)p;

    return 0;
err_mem:
    return -1;
}

void rc_sem_deinit(struct rc_sem *sem)
{
    if (sem == NULL || sem->sem == NULL)
        return;

    sem_destroy((sem_t *)sem->sem);
    rc_free(sem->sem);
    sem->sem = NULL;
}

rc_s32 rc_sem_post(struct rc_sem *sem)
{
    return sem_post((sem_t *)sem->sem);
}

rc_s32 rc_sem_wait(struct rc_sem *sem)
{
    return sem_wait((sem_t *)sem->sem);
}

rc_s32 rc_sem_trywait(struct rc_sem *sem)
{
    return sem_trywait((sem_t *)sem->sem);
}

rc_s32 rc_sem_timedwait(struct rc_sem *sem, rc_u64 time)
{
    struct timespec abstime = {0, 0};
    rc_u64 deadline = 0ll;

    clock_gettime(CLOCK_REALTIME, &abstime);
    deadline = (rc_u64)abstime.tv_sec * 1000000 + (rc_u64)abstime.tv_nsec / 1000;
    deadline += time;

    abstime.tv_sec = (time_t)(deadline / 1000000);
    abstime.tv_nsec = (long)(deadline % 1000000) * 1000;

    return sem_timedwait((sem_t *)sem->sem, &abstime);
}

void rc_sem_get_value(struct rc_sem *sem, rc_s32 *val)
{
    sem_getvalue((sem_t *)sem->sem, val);
}
