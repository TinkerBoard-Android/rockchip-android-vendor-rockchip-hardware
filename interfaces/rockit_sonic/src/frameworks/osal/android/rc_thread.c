// SPDX-License-Identifier: GPL-2.0
/*
 * Linux userspace thread implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#define LOG_ID   RC_LOG_ID_FRAMEWORK
#define LOG_TAG  "rc_thread"

#ifdef CONFIG_CC_GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <sched.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include "rc_thread.h"
#include "rc_log.h"
#include "rc_malloc.h"
#include "rc_common.h"

#define RC_THRD_NAME_LEN    16

struct thread_impl {
    pthread_t tid;
    pthread_attr_t attr;
    rc_s32 priority;
    rc_bool runtime_setpriority;
    char name[RC_THRD_NAME_LEN];
    schedfunc_t sched;
    void *opaque;
};

struct sched_policy_map {
    rc_s32 rc_policy;
    rc_s32 pthread_policy;
};

static const struct sched_policy_map g_sched_map[] = {
    { RC_SCHED_RR,      SCHED_RR },
    { RC_SCHED_FIFO,    SCHED_FIFO },
    { RC_SCHED_OTHER,   SCHED_OTHER }
};

static inline rc_s32 thread_policy_convert_to_rc(rc_s32 pthread_policy)
{
    return rc_find_map_value(pthread_policy, g_sched_map,
                             rc_array_elems(g_sched_map),
                             pthread_policy, rc_policy,
                             RC_SCHED_OTHER);
}

static inline rc_s32 thread_policy_convert_to_pthread(rc_s32 rc_policy)
{
    return rc_find_map_value(rc_policy, g_sched_map,
                             rc_array_elems(g_sched_map),
                             rc_policy, pthread_policy,
                             SCHED_OTHER);
}

static rc_s32 thread_set_sched_priority(struct thread_impl *impl)
{
    rc_s32 ret = 0;
    rc_s32 policy = SCHED_OTHER;
    struct sched_param param;

    ret = pthread_attr_getschedpolicy(&impl->attr, &policy);
    if (ret != 0) {
        RC_LOGE("failed to get schedule policy");
        return ret;
    }

    ret = pthread_attr_getschedparam(&impl->attr, &param);
    if (ret != 0) {
        RC_LOGE("failed to get schedule param");
        return ret;
    }

    ret = pthread_setschedparam(impl->tid, policy, &param);
    if (ret != 0) {
        RC_LOGE("failed to setpriority from pthread");
        return ret;
    }

    if (policy == SCHED_OTHER) {
        if (impl->tid != pthread_self()) {
            RC_LOGE("RC_SCHED_OTHER update priority can only in itself thread");
            return -1;
        }

        // Cannot setPriority with pthread_setschedparam on SCHED_OTHER
        ret = setpriority(PRIO_PROCESS, 0, impl->priority);
        if (ret)
            RC_LOGE("failed to setpriority from pthread");
    }

    return ret;
}

static void *thread_run(void *opaque)
{
    struct thread_impl *impl = (struct thread_impl *)opaque;

    if (pthread_setname_np(impl->tid, impl->name) != 0)
        RC_LOGE("failed to set thread(0x%x) name: %s", (rc_s32)impl->tid, impl->name);

    if (impl->runtime_setpriority) {
        thread_set_sched_priority(impl);
        impl->runtime_setpriority = rc_false;
    }

    if (impl->sched)
        return impl->sched(impl->opaque);

    return NULL;
}

rc_s32 rc_thread_init(struct rc_thread *thread, schedfunc_t sched, void *opaque, const char *name)
{
    struct thread_impl *impl;

    if (thread == NULL)
        return -1;

    impl = rc_calloc_check(sizeof(*impl), err_mem);
    name = name ? name : "rc_thread";
    snprintf(impl->name, sizeof(impl->name), "%.15s", name);

    pthread_attr_init(&impl->attr);
    impl->runtime_setpriority = rc_false;
    impl->priority = getpriority(PRIO_PROCESS, 0);
    impl->sched = sched;
    impl->opaque = opaque;

    thread->thread = impl;

    return 0;
err_mem:
    return -1;
}

void rc_thread_deinit(struct rc_thread *thread)
{
    struct thread_impl *impl;

    if (thread == NULL || thread->thread == NULL)
        return;

    impl = (struct thread_impl *)thread->thread;
    pthread_attr_destroy(&impl->attr);
    rc_free(impl);
    thread->thread = NULL;
}

rc_s32 rc_thread_start(struct rc_thread *thread)
{
    struct thread_impl *impl;

    if (thread == NULL || thread->thread == NULL)
        return -1;

    impl = (struct thread_impl *)thread->thread;
    if (impl->tid != 0) {
        RC_LOGE("The thread %d has been started", (rc_s32)impl->tid);
        return 0;
    }

    if (pthread_create(&impl->tid, &impl->attr, thread_run, impl) != 0) {
        RC_LOGE("Failed to create thread");
        goto err_create;
    }

    return 0;
err_create:
    return -1;
}

rc_s32 rc_thread_stop(struct rc_thread *thread)
{
    struct thread_impl *impl;
    rc_s32 ret = 0;

    if (thread == NULL || thread->thread == NULL)
        return -1;

    impl = (struct thread_impl *)thread->thread;
    if (impl->tid != 0) {
        ret = pthread_join(impl->tid, NULL);
        impl->tid = 0;
    }

    return ret;
}

rc_s32 rc_thread_get_attr(struct rc_thread *thread, struct rc_thread_attr *attr)
{
    struct thread_impl *impl = (struct thread_impl *)thread->thread;
    struct sched_param param;
    rc_s32 policy = SCHED_OTHER;

    if (pthread_attr_getschedpolicy(&impl->attr, &policy))
        return -1;

    if (pthread_attr_getschedparam(&impl->attr, &param))
        return -1;

    attr->sched = thread_policy_convert_to_rc(policy);
    if (attr->sched == RC_SCHED_OTHER)
        attr->priority = impl->priority;
    else
        attr->priority = param.sched_priority;

    return 0;
}

rc_s32 rc_thread_set_attr(struct rc_thread *thread, const struct rc_thread_attr *attr)
{
    struct thread_impl *impl = (struct thread_impl *)thread->thread;
    rc_s32 policy = SCHED_OTHER;
    struct sched_param param;
    rc_s32 ret = 0;
    rc_s32 min_priority = 0;
    rc_s32 max_priority = 0;

    policy = thread_policy_convert_to_pthread(attr->sched);
    ret = pthread_attr_setschedpolicy(&impl->attr, policy);
    if (ret != 0)
        return ret;

    if (policy != SCHED_OTHER) {
        min_priority = sched_get_priority_min(policy);
        max_priority = sched_get_priority_max(policy);
    } else {
        min_priority = -20;
        max_priority = 19;
    }
    impl->priority = rc_clip(attr->priority, min_priority, max_priority);

    ret = pthread_attr_getschedparam(&impl->attr, &param);
    if (ret != 0)
        return ret;

    param.sched_priority = policy != SCHED_OTHER ? impl->priority : 0;

    ret = pthread_attr_setschedparam(&impl->attr, &param);
    if (ret != 0)
        return ret;

    /*
     * If the thread has already been created, priority can be set in real-time,
     * but when the scheduling policy is SCHED_OTHER, it needs to be executed in
     * the callback function.
     */
    if (impl->tid != 0) {
        thread_set_sched_priority(impl);
    } else {
#ifndef CONFIG_OS_ANDROID
        ret = pthread_attr_setinheritsched(&impl->attr, PTHREAD_EXPLICIT_SCHED);
        if (ret != 0)
            return ret;
#endif
        impl->runtime_setpriority = rc_true;
    }

    return 0;
}

rc_s32 rc_thread_bind_cpus(struct rc_thread *thread, rc_s32 *cpus, rc_u32 size)
{
    (void)thread;
    (void)cpus;
    (void)size;

#ifdef CONFIG_CC_GNU_SOURCE
    struct thread_impl *impl = (struct thread_impl *)thread->thread;
    cpu_set_t cpuSet;
    rc_u32 i = 0;

    if (impl->tid == 0)
        return -1;

    if (cpus == NULL || size == 0)
        return -1;

    CPU_ZERO(&cpuSet);
    for (i = 0; i < size; i++)
        CPU_SET(cpus[i], &cpuSet);

    if (sched_setaffinity(impl->tid, sizeof(cpu_set_t), &cpuSet)) {
        RC_LOGE("Failed to sched_setaffinity: %s", strerror(errno));
        return -1;
    }

    return 0;
#else
    return -1;
#endif
}

rc_s32 rc_thread_once(struct rc_thread *thread, void (*run)(void))
{
    pthread_once_t *once;

    if (thread->thread != NULL)
        return 0;

    /**
     * Using the pointer storage space of thread->thread to store
     * pthread_once_t value. pthread_once_t is initialized with
     * PTHREAD_ONCE_INIT, and PTHREAD_ONCE_INIT is set to 0.
     */
    once = (pthread_once_t *)(&thread->thread);
    return pthread_once(once, run);
}

rc_s32 rc_thread_self(void)
{
    return pthread_self();
}
