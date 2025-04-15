// SPDX-License-Identifier: GPL-2.0
/*
 * Atomic operation function header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __BASE_INCLUDE_RC_ATOMIC_H__
#define __BASE_INCLUDE_RC_ATOMIC_H__

#include "rc_type.h"

struct rc_atomic {
    void *atomic;
};

/**
 * @brief Initialize an atomic variable
 *
 * @details This function initializes the atomic variable structure
 *
 * @param atom: Pointer to the atomic variable structure to be initialized
 * @param value: Value to be set
 * @return Return code indicating success or failure
 *  - 0: Success
 *  - Negative value on failure
 */
rc_s32 rc_atomic_init(struct rc_atomic *atom, rc_s32 value);

/**
 * @brief Deinitialize the atomic variable
 *
 * @details This function releases the resources associated with the atomic variable
 *
 * @param atom: Pointer to the atomic variable structure to be deinitialized
 */
void rc_atomic_deinit(struct rc_atomic *atom);

/**
 * @brief Set the value of an atomic variable
 *
 * @details This function sets the value of the atomic variable
 *
 * @param atom: Pointer to the atomic variable structure
 * @param value: Value to be set
 */
void rc_atomic_set(struct rc_atomic *atom, rc_s32 value);

/**
 * @brief Increment the value of an atomic variable
 *
 * @details This function increments the value of the atomic variable by 1
 *
 * @param atom: Pointer to the atomic variable structure
 */
void rc_atomic_inc(struct rc_atomic *atom);

/**
 * @brief Decrement the value of an atomic variable
 *
 * @details This function decrements the value of the atomic variable by 1
 *
 * @param atom: Pointer to the atomic variable structure
 */
void rc_atomic_dec(struct rc_atomic *atom);

/**
 * @brief Read the value of an atomic variable
 *
 * @details This function reads the value of the atomic variable
 *
 * @param atom: Pointer to the atomic variable structure
 * @return Current value of the atomic variable
 */
rc_s32 rc_atomic_read(struct rc_atomic *atom);

/**
 * @brief Increment and return the value of an atomic variable
 *
 * @details This function increments the value of the atomic variable by 1
 *  and returns the updated value.
 *
 * @param atom: Pointer to the atomic variable structure
 * @return Updated value of the atomic variable after incrementing
 */
rc_s32 rc_atomic_inc_return(struct rc_atomic *atom);

/**
 * @brief Decrement and return the value of an atomic variable
 *
 * @details This function decrements the value of the atomic variable by 1
 *  and returns the updated value.
 *
 * @param atom: Pointer to the atomic variable structure
 * @return Updated value of the atomic variable after decrementing
 */
rc_s32 rc_atomic_dec_return(struct rc_atomic *atom);

/**
 * @brief Decrement the value of an atomic variable if it is greater than zero
 *
 * @details This function decrements the value of the atomic variable by 1, only
 *  if the current value is greater than zero, and returns true after the decrement
 *  operation. If the value is not greater than zero, no change is made, and returns
 *  false.
 *
 * @param atom: Pointer to the atomic variable structure
 * @return True if the addition was done
 */
rc_bool rc_atomic_dec_if_positive(struct rc_atomic *atom);

/**
 * @brief Set atomic variable if the current value matches the expected value
 *
 * @details This function sets the value of the atomic variable to the new value if
 *  the current value matches the expected value.
 *
 * @param atom: Pointer to the atomic variable structure
 * @param new_val: New value to be set
 * @param if_val: Expected value
 * @return True if the current value matches the expected value
 */
rc_bool rc_atomic_set_if(struct rc_atomic *atom, rc_s32 new_val, rc_s32 if_val);

/**
 * @brief Try to compare and exchange the value of an atomic variable
 *
 * @details This function tries to compare the value of the atomic variable with the
 *  expected value, and if they match, it sets the value of the atomic variable to the
 *  new value.
 *
 * @param atom: Pointer to the atomic variable structure
 * @param expected: Pointer to the expected value
 * @param new_val: New value to be set
 * @return True if the current value equals to expected value
 */
rc_bool rc_atomic_cmpxchg(struct rc_atomic *atom, rc_s32 *expected, rc_s32 new_val);

#endif  // __BASE_INCLUDE_RC_ATOMIC_H__
