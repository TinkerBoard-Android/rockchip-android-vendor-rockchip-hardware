// SPDX-License-Identifier: GPL-2.0
/*
 * Osal time function header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __OSAL_INCLUDE_RC_TIME_H__
#define __OSAL_INCLUDE_RC_TIME_H__

#include "rc_type.h"

/**
 * @brief Get current time in microseconds
 *
 * @details This function retrieves the current system time in microseconds,
 *  Represents the time difference from January 1, 1970 to the present.
 *
 * @return Current system time in microseconds
 */
rc_u64 rc_time_get_realtime_us(void);

/**
 * @brief Get relative time in microseconds
 *
 * @details This function retrieves the relative time from an unspecified
 *  starting point in microseconds. Represents the time difference from
 *  the boot to the present.
 *
 * @return Relative time in microseconds
 */
rc_u64 rc_time_get_relative_us(void);

/**
 * @brief Sleep for a specified number of milliseconds
 *
 * @details This function causes the current thread to sleep for the specified
 *  number of milliseconds.
 *
 * @param ms: Number of milliseconds to sleep
 * @return 0 on success, or -1 on error with errno set
 */
rc_s32 rc_time_msleep(rc_s64 ms);

/**
 * @brief Sleep for a specified number of microseconds
 *
 * @details This function causes the current thread to sleep for the specified
 *  number of microseconds.
 *
 * @param us: Number of microseconds to sleep
 * @return 0 on success, or -1 on error with errno set
 */
rc_s32 rc_time_usleep(rc_s64 us);

#endif  // __OSAL_INCLUDE_RC_TIME_H__
