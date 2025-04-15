// SPDX-License-Identifier: GPL-2.0
/*
 * Base safequeue function implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#define LOG_ID   RC_LOG_ID_FRAMEWORK
#define LOG_TAG  "rc_safequeue"

#include <stdio.h>
#include <stdlib.h>
#include "rc_log.h"
#include "rc_malloc.h"
#include "rc_safequeue.h"

rc_s32 rc_safequeue_init(struct rc_safequeue *queue, rc_s32 capacity,
                         safequeue_freefunc_t free_func)
{
    if (queue == NULL || capacity <= 0)
        return -1;

    if (rc_spin_init(&queue->lock))
        goto err_ret;

    queue->data = rc_malloc_check(capacity * sizeof(void *), err_lock);
    queue->free_func = free_func;
    queue->capacity = capacity;
    queue->size = 0;
    queue->head = 0;
    queue->tail = -1;

    return 0;
err_lock:
    rc_spin_deinit(&queue->lock);
err_ret:
    return -1;
}

void rc_safequeue_deinit(struct rc_safequeue *queue)
{
    if (queue == NULL || queue->data == NULL)
        return;

    rc_free(queue->data);
    queue->data = NULL;
    queue->size = 0;
    queue->capacity = 0;
    rc_spin_deinit(&queue->lock);
}

rc_s32 rc_safequeue_size(struct rc_safequeue *queue)
{
    return queue->size;
}

rc_bool rc_safequeue_empty(struct rc_safequeue *queue)
{
    return (queue->size == 0);
}

rc_bool rc_safequeue_full(struct rc_safequeue *queue)
{
    return (queue->size == queue->capacity);
}

rc_s32 rc_safequeue_realloc(struct rc_safequeue *queue, rc_s32 capacity)
{
    void *new_data;
    rc_u64 lock_flags;

    if (queue->capacity >= capacity)
        return 0;

    rc_spin_lock_irqsave(&queue->lock, &lock_flags);
    new_data = rc_realloc(queue->data, capacity * sizeof(void *));
    if (new_data) {
        queue->data = new_data;
        queue->capacity = capacity;
    }
    rc_spin_unlock_irqrestore(&queue->lock, lock_flags);

    return new_data ? 0 : -1;
}

rc_s32 rc_safequeue_push(struct rc_safequeue *queue, void *value)
{
    rc_u64 lock_flags;

    rc_spin_lock_irqsave(&queue->lock, &lock_flags);
    if (queue->size == queue->capacity) {
        rc_spin_unlock_irqrestore(&queue->lock, lock_flags);
        return -1;
    }

    queue->tail = (queue->tail + 1) % queue->capacity;
    queue->data[queue->tail] = value;
    queue->size++;
    rc_spin_unlock_irqrestore(&queue->lock, lock_flags);
    return 0;
}

rc_s32 rc_safequeue_push_replace(struct rc_safequeue *queue, void *value, rc_s32 depth)
{
    rc_s32 count = 0;
    rc_u64 lock_flags;
    void *item = NULL;

    if (depth == 0)
        return -1;

    rc_spin_lock_irqsave(&queue->lock, &lock_flags);
    if (depth > queue->capacity || depth < 0)
        depth = queue->capacity;

    if (queue->size >= depth)
        count = queue->size - depth + 1;

    while (count-- > 0) {
        item = queue->data[queue->head];
        queue->head = (queue->head + 1) % queue->capacity;
        queue->size--;
        if (queue->free_func)
            queue->free_func(item);
    }

    queue->tail = (queue->tail + 1) % queue->capacity;
    queue->data[queue->tail] = value;
    queue->size++;
    rc_spin_unlock_irqrestore(&queue->lock, lock_flags);

    return 0;
}

void *rc_safequeue_pop(struct rc_safequeue *queue)
{
    void *item = NULL;
    rc_u64 lock_flags;

    rc_spin_lock_irqsave(&queue->lock, &lock_flags);
    if (queue->size == 0) {
        rc_spin_unlock_irqrestore(&queue->lock, lock_flags);
        return NULL;
    }

    item = queue->data[queue->head];
    queue->head = (queue->head + 1) % queue->capacity;
    queue->size--;
    rc_spin_unlock_irqrestore(&queue->lock, lock_flags);

    return item;
}

void *rc_safequeue_head(struct rc_safequeue *queue)
{
    void *item = NULL;
    rc_u64 lock_flags;

    rc_spin_lock_irqsave(&queue->lock, &lock_flags);
    if (queue->size > 0)
        item = queue->data[queue->head];
    rc_spin_unlock_irqrestore(&queue->lock, lock_flags);

    return item;
}

void rc_safequeue_flush(struct rc_safequeue *queue)
{
    void *item = NULL;
    rc_u64 lock_flags;

    rc_spin_lock_irqsave(&queue->lock, &lock_flags);
    while (queue->size > 0) {
        item = queue->data[queue->head];
        queue->head = (queue->head + 1) % queue->capacity;
        queue->size--;
        if (queue->free_func)
            queue->free_func(item);
    }

    // Reset queue state
    queue->size = 0;
    queue->head = 0;
    queue->tail = -1;
    rc_spin_unlock_irqrestore(&queue->lock, lock_flags);
}
