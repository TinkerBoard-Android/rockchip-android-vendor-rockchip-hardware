// SPDX-License-Identifier: GPL-2.0
/*
 * Linux userspace rcu impllementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#include <pthread.h>
#include "rc_rcu.h"
#include "rc_malloc.h"

struct rcu_impl {
    pthread_rwlock_t lock;
};

rc_s32 rc_rcu_init(struct rc_rcu *rcu)
{
    struct rcu_impl *impl;

    if (rcu == NULL)
        return -1;

    impl = rc_malloc_check(sizeof(*impl), err_mem);
    pthread_rwlock_init(&impl->lock, NULL);
    rcu->rcu = impl;

    return 0;
err_mem:
    return -1;
}

void rc_rcu_deinit(struct rc_rcu *rcu)
{
    struct rcu_impl *impl;

    if (rcu == NULL || rcu->rcu == NULL)
        return;

    impl = rcu->rcu;
    pthread_rwlock_destroy(&impl->lock);
    rc_free(impl);
    rcu->rcu = NULL;
}

rc_s32 rc_rcu_read_lock(struct rc_rcu *rcu)
{
    struct rcu_impl *impl = rcu->rcu;

    return pthread_rwlock_rdlock(&impl->lock);
}

rc_s32 rc_rcu_read_unlock(struct rc_rcu *rcu)
{
    struct rcu_impl *impl = rcu->rcu;

    return pthread_rwlock_unlock(&impl->lock);
}

/*
 * TODO: Implement asynchronous
 * At present, only function callback is implemented on linux userspace,
 * and asynchronous function is not implemented.
 */
void rc_rcu_call(struct rc_rcu *rcu, rcu_callfunc_t call, void *opaque)
{
    struct rcu_impl *impl = rcu->rcu;

    pthread_rwlock_wrlock(&impl->lock);
    call(opaque);
    pthread_rwlock_unlock(&impl->lock);
}

void rc_rcu_sync(struct rc_rcu *rcu)
{
    struct rcu_impl *impl = rcu->rcu;

    pthread_rwlock_wrlock(&impl->lock);
    pthread_rwlock_unlock(&impl->lock);
}
