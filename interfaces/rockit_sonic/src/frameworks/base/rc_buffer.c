// SPDX-License-Identifier: GPL-2.0
/*
 * Base buffer implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#define LOG_ID   RC_LOG_ID_FRAMEWORK
#define LOG_TAG  "rc_buffer"

#include "rc_buffer.h"
#include "rc_log.h"
#include "rc_malloc.h"
#include "rc_allocator.h"

rc_s32 rc_buffer_base_init(struct rc_buffer *buf, struct rc_memory *mem,
                           rc_u32 offset, rc_u32 size)
{
    if (rc_spin_init(&buf->lock))
        return -1;

    if (mem) {
        rc_memory_ref(mem);
    } else {
        mem = rc_memory_create();
        if (!mem) {
            rc_spin_deinit(&buf->lock);
            return -1;
        }
    }

    RC_INIT_LIST_HEAD(&buf->watchers);
    buf->mem_offset = offset;
    buf->size = size;
    buf->mem = mem;

    return 0;
}

void rc_buffer_base_deinit(struct rc_buffer *buf)
{
    rc_memory_unref(buf->mem);
    rc_spin_deinit(&buf->lock);
}

void rc_buffer_base_reset(struct rc_buffer *buf)
{
    buf->flags = 0;
}

void rc_buffer_base_scopy(struct rc_buffer *dst, struct rc_buffer *src)
{
    dst->index = src->index;
    dst->flags = src->flags;
    dst->owner_id = src->owner_id;
}

static struct rc_buffer *buffer_create(struct rc_memory *mem,
                                       rc_u32 offset, rc_u32 size)
{
    struct rc_buffer *buf;

    buf = rc_calloc_check(sizeof(*buf), err_ret);
    if (rc_buffer_base_init(buf, mem, offset, size))
        goto err_buf;

    if (rc_init(buf, 0, rc_buffer_release))
        goto err_deinit;

    rc_buffer_ref(buf);
    rc_buffer_set_type(buf, RC_BUFFER_TYPE_BASE);

    return buf;
err_deinit:
    rc_buffer_base_deinit(buf);
err_buf:
    rc_free(buf);
err_ret:
    RC_LOGE("Failed to create buffer");
    return NULL;
}

struct rc_buffer *rc_buffer_create_with_blk(struct rc_memory *mem,
                                            rc_u32 offset, rc_u32 size)
{
    if (!mem || offset >= size)
        return NULL;

    return buffer_create(mem, offset, size);
}

struct rc_buffer *rc_buffer_create(struct rc_memory *mem)
{
    return buffer_create(mem, 0, mem ? mem->size : 0);
}

struct rc_buffer *rc_buffer_clone(struct rc_buffer *buf)
{
    struct rc_buffer *cloned_buf;

    if (!buf || !buf->mem)
        return NULL;

    cloned_buf = buffer_create(buf->mem, buf->mem_offset, buf->size);
    if (cloned_buf) {
        cloned_buf->length = buf->length;
        cloned_buf->offset = buf->offset;
    }

    return cloned_buf;
}

static inline rc_bool buffer_reuse(struct rc_buffer *buf)
{
    rc_u64 lock_flags;

    rc_spin_lock_irqsave(&buf->lock, &lock_flags);
    /** Notify watcher */
    if (!rc_list_empty(&buf->watchers)) {
        struct rc_list_head *pos, *n;
        struct rc_buffer_watcher *watcher;

        rc_list_for_each_safe(pos, n, &buf->watchers) {
            watcher = rc_list_entry(pos, struct rc_buffer_watcher, list);
            if (watcher->notify_once)
                rc_list_del_init(&watcher->list);
            watcher->notify(buf, watcher);
        }
    }

    if (buf->user.reuse) {
        buf->length = 0;
        buf->offset = 0;
        if (!buf->user.reuse(buf, buf->user.opaque)) {
            rc_spin_unlock_irqrestore(&buf->lock, lock_flags);
            return rc_true;
        }
    }
    rc_spin_unlock_irqrestore(&buf->lock, lock_flags);

    return rc_false;
}

void rc_buffer_release(struct rc_object *obj)
{
    struct rc_buffer *buf;

    if (!obj) {
        RC_LOGE("Attempted to release NULL buffer");
        return;
    }

    buf = rc_obj_to_buffer(obj);
    /** Free user data */
    if (buf->user_data_fcb && buf->user_data) {
        buf->user_data_fcb(buf->user_data);
        buf->user_data_fcb = NULL;
        buf->user_data = NULL;
    }

    /** Notify buffer user whether to reuse buffer */
    if (buffer_reuse(buf))
        return;

    rc_set_releasing(buf);
    rc_buffer_base_deinit(buf);
    rc_deinit(buf);
    rc_free(buf);
}

rc_s32 rc_buffer_realloc(struct rc_buffer *buf, rc_u32 size)
{
    rc_s32 ret = 0;

    if (buf->size != buf->mem->size) {
        RC_LOGE("No support for block memory realloc");
        return -1;
    }

    ret = rc_allocator_realloc(buf->mem, size);
    if (!ret)
        buf->size = size;

    return ret;
}

void rc_buffer_set_range(struct rc_buffer *buf, rc_u32 offset, rc_u32 length)
{
    if (offset + length <= buf->size) {
        buf->offset = offset;
        buf->length = length;
    }
}

void rc_buffer_set_user(struct rc_buffer *buf, struct rc_buffer_user *user)
{
    rc_u64 lock_flags;

    rc_spin_lock_irqsave(&buf->lock, &lock_flags);
    if (user) {
        buf->user.reuse = user->reuse;
        buf->user.opaque = user->opaque;
    } else {
        buf->user.reuse = NULL;
        buf->user.opaque = NULL;
    }
    rc_spin_unlock_irqrestore(&buf->lock, lock_flags);
}

void rc_buffer_add_watcher(struct rc_buffer *buf, struct rc_buffer_watcher *watcher)
{
    rc_u64 lock_flags;

    rc_spin_lock_irqsave(&buf->lock, &lock_flags);
    rc_list_add_tail(&buf->watchers, &watcher->list);
    rc_spin_unlock_irqrestore(&buf->lock, lock_flags);
}

void rc_buffer_del_watcher(struct rc_buffer *buf, struct rc_buffer_watcher *watcher)
{
    rc_u64 lock_flags;

    rc_spin_lock_irqsave(&buf->lock, &lock_flags);
    rc_list_del_init(&watcher->list);
    rc_spin_unlock_irqrestore(&buf->lock, lock_flags);
}

void rc_buffer_set_user_data(struct rc_buffer *buf, void *user_data, data_freefunc_t fcb)
{
    buf->user_data = user_data;
    buf->user_data_fcb = fcb;
}

void *rc_buffer_get_user_data(const struct rc_buffer *buf)
{
    return buf->user_data;
}

void rc_buffer_set_data(const struct rc_buffer *buf, void *data)
{
    rc_memory_set_data(buf->mem, data);
}

void *rc_buffer_get_data(const struct rc_buffer *buf)
{
    struct rc_object *allocator;
    void *data;

    data = rc_memory_get_data(buf->mem);
    if (data)
        return ((rc_u8 *)data + buf->mem_offset);

    allocator = rc_memory_get_allocator(buf->mem);
    if (allocator && !rc_allocator_mmap(buf->mem))
        data = rc_memory_get_data(buf->mem);

    if (!data)
        return NULL;

    return ((rc_u8 *)data + buf->mem_offset);
}

rc_u32 rc_buffer_get_flags(const struct rc_buffer *buf)
{
    return buf->flags;
}
