// SPDX-License-Identifier: GPL-2.0
/*
 * BASE buffer pool function header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __BASE_INCLUDE_RC_BUFFER_POOL_H__
#define __BASE_INCLUDE_RC_BUFFER_POOL_H__

#include "rc_buffer.h"
#include "rc_safequeue.h"
#include "rc_allocator.h"

#define rc_obj_to_buffer_pool(p) rc_container_of(p, struct rc_buffer_pool, obj)
#define rc_pool_buf_wrapper(p)   ((struct rc_buffer **)&(p))
#define rc_buffer_pool_ref(p)    rc_ref(p)
#define rc_buffer_pool_unref(p)  rc_unref(p)
#define rc_buffer_pool_unref_safe(p) \
    { if (p) { rc_unref(p); (p) = NULL; } }

typedef void (*pool_signalfunc_t)(void *opaque);

struct rc_buffer_pool;
struct rc_buffer_pool_user {
    struct rc_buffer_pool *pool;
    struct rc_list_head list;
    buf_reusefunc_t reuse;
    void *opaque;
};

struct rc_buffer_pool_cfg {
    struct rc_allocator *allocator;
    enum rc_buffer_type type;
    rc_u32 initial_count;
    rc_u32 max_count;
    rc_u32 size;
    rc_u32 flags;
};

struct rc_buffer_pool {
    struct rc_object obj;
    struct rc_buffer_pool_cfg cfg;
    struct rc_safequeue total_bufs;
    struct rc_safequeue unused_bufs;
    struct rc_list_head pool_users;
    struct rc_list_head list;
    struct rc_spinlock lock;
    pool_signalfunc_t signal;
};

/** The init/deinit interface is used for subtype initialization */
rc_s32 rc_buffer_pool_base_init(struct rc_buffer_pool *pool,
                                struct rc_buffer_pool_cfg *cfg);
void rc_buffer_pool_base_deinit(struct rc_buffer_pool *pool);

/** Destroy pool using rc_buffer_pool_unref interface */
struct rc_buffer_pool *rc_buffer_pool_create(struct rc_buffer_pool_cfg *cfg);

rc_s32 rc_buffer_pool_import(struct rc_buffer_pool *pool,
                             struct rc_buffer *buf);
rc_s32 rc_buffer_pool_request(struct rc_buffer_pool *pool,
                              struct rc_buffer **buf);

rc_s32 rc_buffer_pool_add_user(struct rc_buffer_pool *pool,
                               struct rc_buffer_pool_user *user);
rc_s32 rc_buffer_pool_del_user(struct rc_buffer_pool *pool,
                               struct rc_buffer_pool_user *user);
rc_s32 rc_buffer_pool_get_unused(struct rc_buffer_pool *pool);
void rc_buffer_pool_set_signal(struct rc_buffer_pool *pool,
                               pool_signalfunc_t signal);

#endif  // __BASE_INCLUDE_RC_BUFFER_POOL_H__
