// SPDX-License-Identifier: GPL-2.0
/*
 * OSAL rcu(read-copy-update) function header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __OSAL_INCLUDE_RC_RCU_H__
#define __OSAL_INCLUDE_RC_RCU_H__

#include "rc_type.h"

struct rc_rcu {
    void *rcu;
};

typedef void (*rcu_callfunc_t)(void *opaque);


/**
 * @brief Initialize an RCU (Read-Copy-Update) structure
 *
 * @details This function initializes an RCU structure for later use. It
 *  prepares the RCU structure to manage read-side critical sections and
 *  updates.
 *
 * @param rcu: Pointer to the RCU structure to initialize
 * @return Return code indicating success or failure
 *  - 0: Success
 *  - Negative value on failure
 */
rc_s32 rc_rcu_init(struct rc_rcu *rcu);

/**
 * @brief Deinitialize the RCU structure
 *
 * @details This function deinitializes the RCU structure, releasing any
 *  resources associated with it. After this call, the RCU structure should
 *  not be used again.
 *
 * @param rcu: Pointer to the RCU structure to deinitialize
 */
void rc_rcu_deinit(struct rc_rcu *rcu);

/**
 * @brief Lock an RCU for read
 *
 * @details This function marks the beginning of an RCU read-side critical
 *  section. The RCU read-side lock should be held during read operations on
 *  RCU-protected data.
 *
 * @param rcu: Pointer to the RCU structure for which to acquire the read lock
 * @return Return code indicating success or failure
 *  - 0: Success
 *  - Negative value on failure
 */
rc_s32 rc_rcu_read_lock(struct rc_rcu *rcu);

/**
 * @brief Unlock an RCU from read
 *
 * @details This function marks the end of an RCU read-side critical section. It
 *  should be called after read operations on RCU-protected data are completed.
 *
 * @param rcu: Pointer to the RCU structure for which to release the read lock
 * @return Return code indicating success or failure
 *  - 0: Success
 *  - Negative value on failure
 */
rc_s32 rc_rcu_read_unlock(struct rc_rcu *rcu);

/**
 * @brief Call an RCU callback function asynchronously
 *
 * @details This function schedules the specified callback function to be called
 *  asynchronously after the current RCU read-side critical sections have ended.
 *  It is used to perform cleanup or update operations in a non-blocking manner.
 *
 * @param rcu: Pointer to the RCU structure
 * @param call: The callback function to be called after RCU grace period
 * @param opaque: A user-defined pointer passed to the callback function
 */
void rc_rcu_call(struct rc_rcu *rcu, rcu_callfunc_t call, void *opaque);

/**
 * @brief Synchronize RCU state
 *
 * @details This function blocks until all ongoing RCU read-side critical
 *  sections on the current CPU have completed.
 *
 * @param rcu: Pointer to the RCU structure to synchronize
 */
void rc_rcu_sync(struct rc_rcu *rcu);

#endif  // __OSAL_INCLUDE_RC_RCU_H__
