// SPDX-License-Identifier: GPL-2.0
/*
 * BASE buffer pool implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#define LOG_ID   RC_LOG_ID_FRAMEWORK
#define LOG_TAG  "rc_buffer_pool"

#include <string.h>
#include "rc_buffer_pool.h"
#include "rc_buffer_helper.h"
#include "rc_errno.h"
#include "rc_malloc.h"
#include "rc_log.h"

static rc_s32 buffer_pool_reuse_buffer(struct rc_buffer *buf, void *opaque)
{
    struct rc_buffer_pool *pool = (struct rc_buffer_pool *)opaque;
    struct rc_buffer_pool_user *user;
    struct rc_list_head *pos, *n;
    rc_u64 lock_flags;
    rc_s32 ret = 0;

    rc_buffer_ref(buf);
    rc_safequeue_push(&pool->unused_bufs, buf);

    rc_spin_lock_irqsave(&pool->lock, &lock_flags);
    rc_list_for_each_safe(pos, n, &pool->pool_users) {
        user = rc_list_entry(pos, struct rc_buffer_pool_user, list);
        ret = user->reuse(buf, user->opaque);
        if (!ret) {
            rc_spin_unlock_irqrestore(&pool->lock, lock_flags);
            goto out;
        }
    }
    rc_spin_unlock_irqrestore(&pool->lock, lock_flags);

    if (pool->signal)
        pool->signal(opaque);
out:
    return 0;
}

static struct rc_buffer *buffer_pool_alloc_buffer(struct rc_buffer_pool *pool,
                                                  rc_bool push_unused)
{
    struct rc_buffer_user buf_user;
    struct rc_buffer *buf;
    struct rc_memory *mem;
    struct rc_alloc_cfg cfg;

    mem = rc_memory_create();
    if (!mem)
        return NULL;

    if (pool->cfg.allocator) {
        memset(&cfg, 0, sizeof(cfg));
        cfg.size = pool->cfg.size;
        cfg.flags = pool->cfg.flags;
        if (rc_allocator_alloc(pool->cfg.allocator, &cfg, mem)) {
            rc_memory_unref(mem);
            return NULL;
        }
    }

    buf = rc_buffer_helper_create_buffer(pool->cfg.type, mem);
    if (buf) {
        if (rc_safequeue_push(&pool->total_bufs, buf)) {
            rc_buffer_unref(buf);
            rc_memory_unref(mem);
            return NULL;
        }

        buf_user.reuse = buffer_pool_reuse_buffer;
        buf_user.opaque = pool;
        rc_buffer_set_user(buf, &buf_user);
        if (push_unused)
            rc_safequeue_push(&pool->unused_bufs, buf);
    }

    rc_memory_unref(mem);
    return buf;
}

/** Clear buffer user */
static inline void buffer_pool_clear_buffer(void *opaque)
{
    struct rc_buffer *buf = (struct rc_buffer *)opaque;

    rc_buffer_set_user(buf, NULL);
}

/** Release unused buffer */
static inline void buffer_pool_release_unused(void *opaque)
{
    struct rc_buffer *buf = (struct rc_buffer *)opaque;

    rc_buffer_unref(buf);
}

static void buffer_pool_release_buffers(struct rc_buffer_pool *pool)
{
    rc_safequeue_flush(&pool->total_bufs);
    rc_safequeue_flush(&pool->unused_bufs);
}

rc_s32 rc_buffer_pool_base_init(struct rc_buffer_pool *pool,
                                struct rc_buffer_pool_cfg *cfg)
{
    struct rc_buffer *buf;
    rc_u32 i = 0;

    if (!cfg->max_count || cfg->initial_count > cfg->max_count) {
        RC_LOGE("The max count of pool must be a positive number");
        return RC_ERR_ILLEGAL_PARAM;
    }

    if (cfg->type >= RC_BUFFER_TYPE_BUTT) {
        RC_LOGE("The type(%d) of buffer is invalid", cfg->type);
        return RC_ERR_ILLEGAL_PARAM;
    }

    RC_INIT_LIST_HEAD(&pool->pool_users);

    if (rc_spin_init(&pool->lock))
        goto err_ret;
    if (rc_safequeue_init(&pool->total_bufs, cfg->max_count,
                          buffer_pool_clear_buffer))
        goto err_spin;
    if (rc_safequeue_init(&pool->unused_bufs, cfg->max_count,
                          buffer_pool_release_unused))
        goto err_total_queue;

    memcpy(&pool->cfg, cfg, sizeof(*cfg));

    /** Delay allocate or register buffer */
    if (!cfg->initial_count)
        goto out;

    for (i = 0; i < cfg->initial_count; i++) {
        buf = buffer_pool_alloc_buffer(pool, rc_true);
        if (!buf) {
            RC_LOGE("Failed to allocate buffer of size(%d)", cfg->size);
            break;
        }
    }

out:
    return RC_OK;
err_total_queue:
    rc_safequeue_deinit(&pool->total_bufs);
err_spin:
    rc_spin_deinit(&pool->lock);
err_ret:
    return RC_ERR_NOMEM;
}

void rc_buffer_pool_base_deinit(struct rc_buffer_pool *pool)
{
    buffer_pool_release_buffers(pool);
    rc_safequeue_deinit(&pool->unused_bufs);
    rc_safequeue_deinit(&pool->total_bufs);
    rc_spin_deinit(&pool->lock);
}

static void buffer_pool_release(struct rc_object *obj)
{
    struct rc_list_head *pos, *n;
    struct rc_buffer_pool *pool;
    struct rc_buffer_pool_user *user;

    pool = rc_obj_to_buffer_pool(obj);
    rc_set_releasing(pool);

    rc_list_for_each_safe(pos, n, &pool->pool_users) {
        user = rc_list_entry(pos, struct rc_buffer_pool_user, list);
        rc_list_del_init(&user->list);
    }

    rc_buffer_pool_base_deinit(pool);
    rc_deinit(pool);
    rc_free(pool);
}

struct rc_buffer_pool *rc_buffer_pool_create(struct rc_buffer_pool_cfg *cfg)
{
    struct rc_buffer_pool *pool;

    pool = rc_calloc_check(sizeof(*pool), err_ret);
    if (rc_buffer_pool_base_init(pool, cfg))
        goto err_pool;

    if (rc_init(pool, 0, buffer_pool_release))
        goto err_deinit;

    rc_buffer_pool_ref(pool);

    return pool;
err_deinit:
    rc_buffer_pool_base_deinit(pool);
err_pool:
    rc_free(pool);
err_ret:
    return NULL;
}

rc_s32 rc_buffer_pool_import(struct rc_buffer_pool *pool, struct rc_buffer *buf)
{
    struct rc_buffer_user buf_user;

    if (rc_safequeue_full(&pool->total_bufs)) {
        RC_LOGE("Exceeded the max count(%d) of buffers", pool->cfg.max_count);
        return RC_ERR_FULL;
    }

    if (rc_safequeue_push(&pool->total_bufs, buf))
        return RC_ERR_FULL;

    rc_buffer_ref(buf);
    buf_user.reuse = buffer_pool_reuse_buffer;
    buf_user.opaque = pool;
    rc_buffer_set_user(buf, &buf_user);
    rc_safequeue_push(&pool->unused_bufs, buf);

    return RC_OK;
}

rc_s32 rc_buffer_pool_request(struct rc_buffer_pool *pool, struct rc_buffer **buf)
{
    struct rc_buffer *req_buf = NULL;

    if (!rc_safequeue_empty(&pool->unused_bufs))
        req_buf = rc_safequeue_pop(&pool->unused_bufs);

    if (!req_buf && !rc_safequeue_full(&pool->total_bufs))
        req_buf = buffer_pool_alloc_buffer(pool, rc_false);

    if (req_buf) {
        *buf = req_buf;
        return RC_OK;
    } else {
        return RC_ERR_NOBUF;
    }
}

rc_s32 rc_buffer_pool_add_user(struct rc_buffer_pool *pool,
                               struct rc_buffer_pool_user *user)
{
    rc_u64 lock_flags;

    if (!user || !user->reuse)
        return RC_ERR_ILLEGAL_PARAM;

    if (user->pool) {
        RC_LOGW("Do not allow duplicate additions");
        return RC_ERR_NOT_PERM;
    }

    rc_spin_lock_irqsave(&pool->lock, &lock_flags);
    rc_list_add_tail(&user->list, &pool->pool_users);
    user->pool = pool;
    rc_spin_unlock_irqrestore(&pool->lock, lock_flags);
    rc_buffer_pool_ref(pool);

    return RC_OK;
}

rc_s32 rc_buffer_pool_del_user(struct rc_buffer_pool *pool,
                               struct rc_buffer_pool_user *user)
{
    rc_u64 lock_flags;

    if (!user || !user->reuse)
        return RC_ERR_ILLEGAL_PARAM;

    if (!user->pool) {
        RC_LOGW("Do not allowed to delete user who have not been added");
        return RC_ERR_NOT_PERM;
    }

    rc_spin_lock_irqsave(&pool->lock, &lock_flags);
    rc_list_del_init(&user->list);
    user->pool = NULL;
    rc_spin_unlock_irqrestore(&pool->lock, lock_flags);
    rc_buffer_pool_unref(pool);

    return RC_OK;
}

rc_s32 rc_buffer_pool_get_unused(struct rc_buffer_pool *pool)
{
    if (rc_safequeue_full(&pool->total_bufs)) {
        return rc_safequeue_size(&pool->unused_bufs);
    } else {
        rc_s32 count = rc_safequeue_size(&pool->unused_bufs);

        /** add unallocated buffer */
        count += pool->cfg.max_count - rc_safequeue_size(&pool->total_bufs);
        return count;
    }
}

void rc_buffer_pool_set_signal(struct rc_buffer_pool *pool,
                                 pool_signalfunc_t signal)
{
    pool->signal = signal;
}
