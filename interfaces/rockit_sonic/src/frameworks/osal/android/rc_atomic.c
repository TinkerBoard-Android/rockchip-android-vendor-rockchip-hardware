// SPDX-License-Identifier: GPL-2.0
/*
 * Linux userspace atomic operation implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#include <stdio.h>
#include <stdlib.h>
#include "rc_atomic.h"
#include "rc_malloc.h"
#include <pthread.h>

struct rc_atomic_impl {
    rc_s32 value;
    pthread_mutex_t mutex;
};

rc_s32 rc_atomic_init(struct rc_atomic *atom, rc_s32 value)
{
    struct rc_atomic_impl *impl;

    if (atom == NULL)
        return -1;

    impl = rc_malloc_check(sizeof(*impl), err_mem);
    pthread_mutex_init(&impl->mutex, NULL);
    impl->value = value;
    atom->atomic = impl;

    return 0;
err_mem:
    return -1;
}

void rc_atomic_deinit(struct rc_atomic *atom)
{
    struct rc_atomic_impl *impl;

    if (atom == NULL || atom->atomic == NULL)
        return;

    impl = atom->atomic;
    pthread_mutex_destroy(&impl->mutex);
    rc_free(impl);
    atom->atomic = NULL;
}

void rc_atomic_set(struct rc_atomic *atom, rc_s32 value)
{
    struct rc_atomic_impl *impl;

    impl = atom->atomic;
    pthread_mutex_lock(&impl->mutex);
    impl->value = value;
    pthread_mutex_unlock(&impl->mutex);
}

void rc_atomic_inc(struct rc_atomic *atom)
{
    struct rc_atomic_impl *impl;

    impl = atom->atomic;
    pthread_mutex_lock(&impl->mutex);
    impl->value++;
    pthread_mutex_unlock(&impl->mutex);
}

void rc_atomic_dec(struct rc_atomic *atom)
{
    struct rc_atomic_impl *impl;

    impl = atom->atomic;
    pthread_mutex_lock(&impl->mutex);
    impl->value--;
    pthread_mutex_unlock(&impl->mutex);
}

rc_s32 rc_atomic_read(struct rc_atomic *atom)
{
    struct rc_atomic_impl *impl;

    impl = atom->atomic;
    return impl->value;
}

rc_s32 rc_atomic_inc_return(struct rc_atomic *atom)
{
    rc_s32 ret;
    struct rc_atomic_impl *impl;

    impl = atom->atomic;
    pthread_mutex_lock(&impl->mutex);
    impl->value++;
    ret = impl->value;
    pthread_mutex_unlock(&impl->mutex);

    return ret;
}

rc_s32 rc_atomic_dec_return(struct rc_atomic *atom)
{
    rc_s32 ret;
    struct rc_atomic_impl *impl;

    impl = atom->atomic;
    pthread_mutex_lock(&impl->mutex);
    impl->value--;
    ret = impl->value;
    pthread_mutex_unlock(&impl->mutex);

    return ret;
}

rc_bool rc_atomic_dec_if_positive(struct rc_atomic *atom)
{
    rc_bool ret = rc_false;
    struct rc_atomic_impl *impl;

    impl = atom->atomic;
    pthread_mutex_lock(&impl->mutex);
    if (impl->value > 0) {
        impl->value--;
        ret = rc_true;
    }
    pthread_mutex_unlock(&impl->mutex);

    return ret;
}

rc_bool rc_atomic_set_if(struct rc_atomic *atom, rc_s32 new_val, rc_s32 if_val)
{
    rc_bool ret = rc_false;
    struct rc_atomic_impl *impl;

    impl = atom->atomic;
    pthread_mutex_lock(&impl->mutex);
    if (impl->value == if_val) {
        impl->value = new_val;
        ret = rc_true;
    }
    pthread_mutex_unlock(&impl->mutex);

    return ret;
}

rc_bool rc_atomic_cmpxchg(struct rc_atomic *atom, rc_s32 *expected, rc_s32 new_val)
{
    rc_bool ret = rc_false;
    struct rc_atomic_impl *impl;

    impl = atom->atomic;
    pthread_mutex_lock(&impl->mutex);
    if (impl->value == *expected) {
        impl->value = new_val;
        ret = rc_true;
    }
    pthread_mutex_unlock(&impl->mutex);

    return ret;
}
