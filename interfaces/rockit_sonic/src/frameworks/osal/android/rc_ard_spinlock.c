// SPDX-License-Identifier: GPL-2.0
/*
 * Android spin lock implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#include "rc_spinlock.h"
#include "rc_malloc.h"

struct rc_spinlock_impl {
    rc_s64 owner;
    rc_s64 ticket;
};

rc_s32 rc_spin_init(struct rc_spinlock *lock)
{
    struct rc_spinlock_impl *impl;

    if (lock == NULL)
        return -1;

    impl = rc_malloc_check(sizeof(*impl), err_mem);
    impl->owner = 0;
    impl->ticket = 0;
    lock->lock = impl;

    return 0;
err_mem:
    return -1;
}

void rc_spin_deinit(struct rc_spinlock *lock)
{
    if (lock == NULL || lock->lock == NULL)
        return;

    rc_free(lock->lock);
    lock->lock = NULL;
}

rc_s32 rc_spin_lock(struct rc_spinlock *lock)
{
    struct rc_spinlock_impl *impl = (struct rc_spinlock_impl *)lock->lock;
    rc_s64 ticket = __sync_fetch_and_add(&impl->ticket, 1);

    while (impl->owner != ticket)
        asm volatile("nop" ::: "memory");

    return 0;
}

rc_s32 rc_spin_trylock(struct rc_spinlock *lock)
{
    struct rc_spinlock_impl *impl = (struct rc_spinlock_impl *)lock->lock;
    rc_s64 current = impl->ticket;
    rc_s64 owner = impl->owner;
    rc_s64 ticket = 0;

    if (owner != current)
        return -1;

    ticket = __sync_val_compare_and_swap(&impl->ticket, current, current + 1);
    if (ticket == current)
        return 0;
    else
        return -1;
}

rc_s32 rc_spin_unlock(struct rc_spinlock *lock)
{
    struct rc_spinlock_impl *impl = (struct rc_spinlock_impl *)lock->lock;

    __sync_fetch_and_add(&impl->owner, 1);
    return 0;
}

rc_s32 rc_spin_lock_irqsave(struct rc_spinlock *lock, rc_u64 *flags)
{
    struct rc_spinlock_impl *impl = (struct rc_spinlock_impl *)lock->lock;
    rc_s64 ticket = __sync_fetch_and_add(&impl->ticket, 1);

    while (impl->owner != ticket)
        asm volatile("nop" ::: "memory");

    (void)flags;
    return 0;
}

rc_s32 rc_spin_unlock_irqrestore(struct rc_spinlock *lock, rc_u64 flags)
{
    struct rc_spinlock_impl *impl = (struct rc_spinlock_impl *)lock->lock;

    (void)flags;
    __sync_fetch_and_add(&impl->owner, 1);
    return 0;
}
