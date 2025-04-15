// SPDX-License-Identifier: GPL-2.0
/*
 * Base safequeue function header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __BASE_INCLUDE_RC_SAFEQUEUE_H__
#define __BASE_INCLUDE_RC_SAFEQUEUE_H__

#include "rc_type.h"
#include "rc_spinlock.h"

typedef void (*safequeue_freefunc_t)(void *opaque);

struct rc_safequeue {
    struct rc_spinlock lock;
    safequeue_freefunc_t free_func;
    void **data;
    rc_s32 capacity;
    rc_s32 size;
    rc_s32 head;
    rc_s32 tail;
};

/**
 * @brief Initialize a thread-safe queue
 *
 * @details This function initializes a thread-safe queue
 *
 * @param queue: Pointer to the queue structure to be initialized
 * @param capacity: Capacity of the queue
 * @param free_func: Function pointer to release memory of elements
 *  in the queue (can be set to NULL if not needed).
 * @return Return code indicating success or failure
 *  - 0: Success
 *  - Negative value on failure
 */
rc_s32 rc_safequeue_init(struct rc_safequeue *queue, rc_s32 capacity,
                         safequeue_freefunc_t free_func);

/**
 * @brief Deinitialize the thread-safe queue
 *
 * @details This function deinitializes the thread-safe queue
 *
 * @param queue: Pointer to the queue structure to be deinitialized
 */
void rc_safequeue_deinit(struct rc_safequeue *queue);

/**
 * @brief Get the number of elements in the thread-safe queue
 *
 * @details This function retrieves the number of elements in the
 *  thread-safe queue.
 *
 * @param queue: Pointer to the queue structure
 * @return Number of elements in the queue
 */
rc_s32 rc_safequeue_size(struct rc_safequeue *queue);

/**
 * @brief Check if the thread-safe queue is empty
 *
 * @details This function checks if the thread-safe queue is empty
 *
 * @param queue: Pointer to the queue structure
 * @return Return whether the queue is empty
 *  - rc_true (1) if the queue is empty
 *  - rc_false (0) if the queue is not empty
 */
rc_bool rc_safequeue_empty(struct rc_safequeue *queue);

/**
 * @brief Check if the thread-safe queue is full
 *
 * @details This function checks if the thread-safe queue is full
 *
 * @param queue: Pointer to the queue structure
 * @return Return whether the queue is full
 *  - rc_true (1) if the queue is full
 *  - rc_false (0) if the queue is not full
 */
rc_bool rc_safequeue_full(struct rc_safequeue *queue);

/**
 * @brief Reallocate the thread-safe queue to a new capacity
 *
 * @details This function resizes the thread-safe queue to accommodate
 *  specified capacity. If the new capacity is smaller than the current
 *  capacity, the function does nothing and returns success.
 *
 * @param queue Pointer to the queue structure
 * @param capacity New capacity for the queue. Must be greater than 0 and
 *  greater than or equal to the current capacity to trigger reallocation.
 *
 * @return Return code indicating the success or failure of the operation.
 *  - 0: Success. The queue was either resized or no action was needed.
 *  - Negative value: Failure. An error occurred during reallocation
 *    (e.g., invalid capacity or memory allocation failure).
 */
rc_s32 rc_safequeue_realloc(struct rc_safequeue *queue, rc_s32 capacity);

/**
 * @brief Push an element into the thread-safe queue
 *
 * @details This function pushes an element into the thread-safe queue
 *
 * @param queue: Pointer to the queue structure
 * @param value: Pointer to the element to be pushed
 * @return Return code indicating success or failure
 *  - 0: Success
 *  - Negative value on failure
 */
rc_s32 rc_safequeue_push(struct rc_safequeue *queue, void *value);

/**
 * @brief Push an element into the thread-safe queue,
 *  replacing older elements if needed
 *
 * @details This function pushes an element into the thread-safe queue with
 *  a specified depth limit. If the queue size exceeds the specified depth,
 *  older elements are removed to make space for the new element. This ensures
 *  that the queue does not grow beyond the desired depth.
 *
 * @param queue Pointer to the queue structure
 * @param value Pointer to the element to be pushed into the queue
 * @param depth Maximum allowed depth of the queue. If the queue size exceeds
 *  this value, older elements are removed. A depth of 0 indicates an invalid
 *  input and results in a failure.
 *
 * @return Return code indicating the success or failure of the operation.
 *  - 0: Success. The element was successfully added to the queue.
 *  - Negative value: Failure. An error occurred (e.g., invalid depth).
 */
rc_s32 rc_safequeue_push_replace(struct rc_safequeue *queue, void *value, rc_s32 depth);

/**
 * @brief Pop an element from the thread-safe queue
 *
 * @details This function pops an element from the thread-safe queue
 *
 * @param queue: Pointer to the queue structure
 * @return Pointer to the element popped from the queue
 *  - Normal pointer when success
 *  - NULL if the queue is empty
 */
void *rc_safequeue_pop(struct rc_safequeue *queue);

/**
 * @brief Get the element at the head of the thread-safe queue
 *
 * @details This function retrieves the element at the head of the thread-safe
 *  queue without removing it from the queue.
 *
 * @param queue : Pointer to the queue structure
 * @return Pointer to the element at the head of the queue, or NULL if the queue
 *  is empty.
 */
void *rc_safequeue_head(struct rc_safequeue *queue);

/**
 * @brief Flush the thread-safe queue
 *
 * @details This function flushes the thread-safe queue (removes all elements)
 *
 * @param queue: Pointer to the queue structure
 */
void rc_safequeue_flush(struct rc_safequeue *queue);

#endif  // __BASE_INCLUDE_RC_SAFEQUEUE_H__
