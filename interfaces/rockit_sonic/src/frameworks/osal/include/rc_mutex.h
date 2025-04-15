// SPDX-License-Identifier: GPL-2.0
/*
 * OSAL mutex function header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __OSAL_INCLUDE_RC_MUTEX_H__
#define __OSAL_INCLUDE_RC_MUTEX_H__

#include "rc_type.h"

struct rc_mutex {
    void *mutex;
};

/**
 * @brief Initialize a mutex
 *
 * @details This function initializes a mutex for later use
 *
 * @param mutex: Pointer to the lock structure to initialize
 * @return Return code indicating success or failure
 *  - 0: Success
 *  - Negative value on failure
 */
rc_s32 rc_mutex_init(struct rc_mutex *mutex);

/**
 * @brief Deinitialize the mutex
 *
 * @details This function deinitializes the specified mutex, freeing any associated
 *  resources. After calling this function, the mutex should not be used again.
 *
 * @param mutex: Pointer to the lock structure to deinitialize
 */
void rc_mutex_deinit(struct rc_mutex *mutex);

/**
 * @brief Lock a mutex
 *
 * @details This function locks the specified mutex. If the mutex is already locked
 *  by another thread, the calling thread will block until it can obtain the lock.
 *
 * @param mutex: Pointer to the lock structure to lock
 * @return Return code indicating success or failure
 *  - 0: Success
 *  - Negative value on failure
 */
rc_s32 rc_mutex_lock(struct rc_mutex *mutex);

/**
 * @brief Lock a mutex with interruptible option
 *
 * @details This function locks the specified mutex. If the mutex is already locked
 *  by another thread, the calling thread can be interrupted (e.g., by a signal)
 *  while waiting for the lock.
 *
 * @param mutex: Pointer to the lock structure to lock
 * @return Return code indicating success or failure
 *  - 0: Success
 *  - Negative value on failure
 */
rc_s32 rc_mutex_lock_interruptible(struct rc_mutex *mutex);

/**
 * @brief Try to lock a mutex
 *
 * @details This function attempts to lock the specified mutex, but it does not
 *  block. If the mutex is already locked by another thread, it returns immediately
 *  without waiting.
 *
 * @param mutex: Pointer to the lock structure to try to lock
 * @return Return code indicating success or failure
 *  - 0: Success (mutex acquired)
 *  - -1: Failure (mutex already locked by another thread)
 */
rc_s32 rc_mutex_trylock(struct rc_mutex *mutex);

/**
 * @brief Unlock a mutex
 *
 * @details This function unlocks the specified mutex, allowing other threads to
 *  acquire it.
 *
 * @param mutex: Pointer to the lock structure to unlock
 * @return Return code indicating success or failure
 *  - 0: Success
 *  - Negative value on failure
 */
rc_s32 rc_mutex_unlock(struct rc_mutex *mutex);

#endif  // __OSAL_INCLUDE_RC_MUTEX_H__
