// SPDX-License-Identifier: GPL-2.0
/*
 * OSAL semaphore function header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __OSAL_INCLUDE_RC_SEM_H__
#define __OSAL_INCLUDE_RC_SEM_H__

#include "rc_type.h"

struct rc_sem {
    void *sem;
};

/**
 * @brief Initialize a semaphore
 *
 * @details This function initializes a semaphore with the specified initial
 *  value. A semaphore is a synchronization primitive used for managing access
 *  to shared resources.
 *
 * @param sem: Pointer to the semaphore to be initialized
 * @param val: The initial value for the semaphore
 * @return Return code indicating success or failure
 *  - 0: Success (semaphore initialized)
 *  - Negative value on failure
 */
rc_s32 rc_sem_init(struct rc_sem *sem, rc_s32 val);

/**
 * @brief Deinitialize the semaphore
 *
 * @details This function releases any resources associated with the specified
 *  semaphore. After calling this function, the semaphore should not be used
 *  again without re-initialization.
 *
 * @param sem: Pointer to the semaphore to be deinitialized
 */
void rc_sem_deinit(struct rc_sem *sem);

/**
 * @brief Increment the value of a semaphore
 *
 * @details This function increments the value of the specified semaphore.
 *  It can be used to signal or release a waiting task that is blocked on
 *  the semaphore.
 *
 * @param sem: Pointer to the semaphore increment
 * @return Return code indicating success or failure
 *  - 0: Success (semaphore incremented)
 *  - Negative value on failure
 */
rc_s32 rc_sem_post(struct rc_sem *sem);

/**
 * @brief Wait for a semaphore to become available
 *
 * @details This function waits for the specified semaphore to become available.
 *  If the semaphore is currently at zero, the calling task will block until the
 *  semaphore is posted by another task.
 *
 * @param sem: Pointer to the semaphore to wait for
 * @return Return code indicating success or failure
 *  - 0: Success (semaphore acquired)
 *  - Negative value on failure
 */
rc_s32 rc_sem_wait(struct rc_sem *sem);

/**
 * @brief Try to wait for a semaphore without blocking
 *
 * @details This function attempts to wait for the specified semaphore, but it
 *  does not block. If the semaphore is currently at zero, it returns immediately
 *  without waiting.
 *
 * @param sem: Pointer to the semaphore try to wait for
 * @return Return code indicating success or failure
 *  - 0: Success (semaphore acquired)
 *  - Negative value on failure (semaphore not available, already acquired)
 */
rc_s32 rc_sem_trywait(struct rc_sem *sem);

/**
 * @brief Wait for a semaphore with a timeout
 *
 * @details This function waits for the specified semaphore with a specified
 *  timeout period. If the semaphore becomes available within the timeout period,
 *  the function returns with success; otherwise, it returns with a failure.
 *
 * @param sem: Pointer to the semaphore wait for
 * @param time: Timeout in microseconds
 * @return Return code indicating success or failure
 *  - 0: Success (semaphore acquired within the timeout)
 *  - Negative value on failure (semaphore not available within the timeout)
 */
rc_s32 rc_sem_timedwait(struct rc_sem *sem, rc_u64 time);

/**
 * @brief Get the current value of a semaphore
 *
 * @details This function retrieves the current value of the specified semaphore
 *  and stores it in the provided pointer.
 *
 * @param sem: Pointer to the semaphore get the value from
 * @param[out] val: Pointer to store the current value
 */
void rc_sem_get_value(struct rc_sem *sem, rc_s32 *val);

#endif  // __OSAL_INCLUDE_RC_SEM_H__
