// SPDX-License-Identifier: GPL-2.0
/*
 * Base queue function header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __BASE_INCLUDE_RC_QUEUE_H__
#define __BASE_INCLUDE_RC_QUEUE_H__

#include "rc_type.h"

typedef void (*queue_freefunc_t)(void *opaque);

struct rc_queue {
    void **data;
    rc_s32 capacity;
    rc_s32 size;
    rc_s32 head;
    rc_s32 tail;
};

/**
 * @brief Initialize a new queue
 *
 * @details This function initializes a new queue with the specified capacity
 *
 * @param queue: Pointer to the queue structure to be created
 * @param capacity: Capacity of the queue to be created
 * @return Return code indicating success or failure
    - 0: Success
 *  - Negative value on failure
 */
rc_s32 rc_queue_init(struct rc_queue *queue, rc_s32 capacity);

/**
 * @brief Deinitialize the queue
 *
 * @details This function deinitializes a queue and frees its resources
 *
 * @param queue: Pointer to the queue structure to be deinitialized
 */
void rc_queue_deinit(struct rc_queue *queue);

/**
 * @brief Get the number of elements in the queue
 *
 * @details This function returns the number of elements in the queue
 *
 * @param queue: Pointer to the queue structure
 * @return Number of elements in the queue
 */
rc_s32 rc_queue_size(struct rc_queue *queue);

/**
 * @brief Check if the queue is empty
 *
 * @details This function checks if the queue is empty
 *
 * @param queue: Pointer to the queue structure to be checked
 * @return Return bool which queue empty or not
 *  - rc_true (1) if the queue is empty
 *  - rc_false (0) if the queue is not empty
 */
rc_bool rc_queue_empty(struct rc_queue *queue);

/**
 * @brief Check if the queue is full
 *
 * @details This function checks if the queue is full
 *
 * @param queue: Pointer to the queue structure to be checked
 * @return Return bool which queue full or not
 *  - rc_true (1) if the queue is full
 *  - rc_false (0) if the queue is not full
 */
rc_bool rc_queue_full(struct rc_queue *queue);

/**
 * @brief Push an element into the queue
 *
 * @details This function pushes an element into the queue
 *
 * @param queue: Pointer to the queue structure
 * @param value: Pointer to the element to be pushed into the queue
 * @return Return code indicating success or failure
 *  - 0: Success
 *  - Negative value on failure
 */
rc_s32 rc_queue_push(struct rc_queue *queue, void *value);

/**
 * @brief Pop an element from the queue
 *
 * @details This function pops an element from the queue
 *
 * @param queue: Pointer to the queue structure
 * @return Pointer to the element popped from the queue
 *  - Normal pointer when success
 *  - NULL if the queue is empty
 */
void *rc_queue_pop(struct rc_queue *queue);

/**
 * @brief Get the element at the head of the queue
 *
 * @details This function retrieves the element at the head of the
 *  queue without removing it from the queue.
 *
 * @param queue: Pointer to the queue structure
 * @return Pointer to the element at the head of the queue, or NULL
 *  if the queue is empty.
 */
void *rc_queue_head(struct rc_queue *queue);

/**
 * @brief Flush the queue
 *
 * @details This function clears the queue and resets its state
 *
 * @param queue: Pointer to the queue structure
 * @param release: Function pointer to release memory of elements in
 *  the queue (can be set to NULL if not needed).
 */
void rc_queue_flush(struct rc_queue *queue, queue_freefunc_t release);

#endif  // __BASE_INCLUDE_RC_QUEUE_H__
