// SPDX-License-Identifier: GPL-2.0
/*
 * Base queue function implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#define LOG_ID   RC_LOG_ID_FRAMEWORK
#define LOG_TAG  "rc_queue"

#include <stdio.h>
#include <stdlib.h>
#include "rc_queue.h"
#include "rc_malloc.h"
#include <utils/Log.h>

rc_s32 rc_queue_init(struct rc_queue *queue, rc_s32 capacity)
{
    if (queue == NULL)
        return -1;

    queue->data = rc_malloc_check(capacity * sizeof(void *), err_mem);
    queue->capacity = capacity;
    queue->size = 0;
    queue->head = 0;
    queue->tail = -1;

    return 0;
err_mem:
    return -1;
}

void rc_queue_deinit(struct rc_queue *queue)
{
    if (queue == NULL || queue->data == NULL)
        return;

    rc_free(queue->data);
    queue->data = NULL;
    queue->size = 0;
    queue->capacity = 0;
}

rc_s32 rc_queue_size(struct rc_queue *queue)
{
    return queue->size;
}

rc_bool rc_queue_empty(struct rc_queue *queue)
{
    return (queue->size == 0);
}

rc_bool rc_queue_full(struct rc_queue *queue)
{
    return (queue->size == queue->capacity);
}

rc_s32 rc_queue_push(struct rc_queue *queue, void *value)
{
    if (queue->size == queue->capacity)
        return -1;

    queue->tail = (queue->tail + 1) % queue->capacity;
    queue->data[queue->tail] = value;
    queue->size++;

    return 0;
}

void *rc_queue_pop(struct rc_queue *queue)
{
    void *item = NULL;

    if (queue->size == 0)
        return NULL;

    item = queue->data[queue->head];
    queue->head = (queue->head + 1) % queue->capacity;
    queue->size--;
    return item;
}

void *rc_queue_head(struct rc_queue *queue)
{
    if (queue->size == 0)
        return NULL;

    return queue->data[queue->head];
}

void rc_queue_flush(struct rc_queue *queue, queue_freefunc_t release)
{
    void *item = NULL;

    while (queue->size > 0) {
        item = queue->data[queue->head];
        queue->head = (queue->head + 1) % queue->capacity;
        queue->size--;
        if (release != NULL)
            release(item);
    }

    // Reset queue state
    queue->size = 0;
    queue->head = 0;
    queue->tail = -1;
}
