// SPDX-License-Identifier: GPL-2.0
/*
 * OSAL spin lock function header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __OSAL_INCLUDE_RC_SPINLOCK_H__
#define __OSAL_INCLUDE_RC_SPINLOCK_H__

#include "rc_type.h"

struct rc_spinlock {
    void *lock;
};

/**
 * @brief Initialize a spinlock
 *
 * @details This function initializes a spinlock for later use
 *
 * @param lock: Pointer to the spin lock structure to initialize
 * @return Return code indicating success or failure
 *  - 0: Success
 *  - Negative value on failure
 */
rc_s32 rc_spin_init(struct rc_spinlock *lock);

/**
 * @brief Deinitialize the spinlock
 *
 * @details This function deinitializes the specified spinlock, freeing any
 *  associated resources. After calling this function, the spinlock should
 *  not be used again.
 *
 * @param lock: Pointer to the spin lock structure to deinitialize
 */
void rc_spin_deinit(struct rc_spinlock *lock);

/**
 * @brief Try to lock a spinlock
 *
 * @details This function attempts to lock the specified spinlock. If the
 *  spinlock is already locked by another thread, it returns immediately
 *  without waiting.
 *
 * @param lock: Pointer to the spin lock structure to try to lock
 * @return Return code indicating success or failure.
 *  - 0: Success (spinlock acquired)
 *  - -1: Failure (spinlock already locked by another thread)
 */
rc_s32 rc_spin_trylock(struct rc_spinlock *lock);

/**
 * @brief Lock a spinlock
 *
 * @details This function locks the specified spinlock. If the spinlock is
 *  already locked by another thread, the calling thread will spin (busy-wait)
 *  until it can obtain the lock.
 *
 * @param lock: Pointer to the spin lock structure to lock
 * @return Return code indicating success or failure
 *  - 0: Success
 *  - Negative value on failure
 */
rc_s32 rc_spin_lock(struct rc_spinlock *lock);

/**
 * @brief Unlock a spinlock
 *
 * @details This function unlocks the specified spinlock, allowing other
 *  threads to acquire it.
 *
 * @param lock: Pointer to the spin lock structure  to unlock
 * @return Return code indicating success or failure
 *  - 0: Success
 *  - Negative value on failure
 */
rc_s32 rc_spin_unlock(struct rc_spinlock *lock);

/**
 * @brief Lock a spinlock and save IRQ state
 *
 * @details This function locks the specified spinlock while also saving the
 *  current interrupt state. It's used in scenarios where you need to disable
 *  interrupts while holding the lock.
 *
 * @param lock: Pointer to the spin lock structure to lock
 * @param[out] flags: Pointer to a variable to store the saved interrupt state
 * @return Return code indicating success or failure
 *  - 0: Success
 *  - Negative value on failure
 */
rc_s32 rc_spin_lock_irqsave(struct rc_spinlock *lock, rc_u64 *flags);

/**
 * @brief Unlock a spinlock and restore IRQ state
 *
 * @details This function unlocks the specified spinlock and restores the
 *  interrupt state that was previously saved using rc_spin_lock_irqsave.
 *
 * @param lock: Pointer to the spin lock structure to unlock
 * @param flags: Variable containing the saved interrupt state
 * @return Return code indicating success or failure
 *  - 0: Success
 *  - Negative value on failure
 */
rc_s32 rc_spin_unlock_irqrestore(struct rc_spinlock *lock, rc_u64 flags);

#endif  // __OSAL_INCLUDE_RC_SPINLOCK_H__
