// SPDX-License-Identifier: GPL-2.0
/*
 * Linux userspace time function implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#define LOG_ID   RC_LOG_ID_FRAMEWORK
#define LOG_TAG  "rc_time"

#include <time.h>
#include <unistd.h>
#include "rc_time.h"

rc_u64 rc_time_get_realtime_us(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_REALTIME, &ts);
    return (rc_u64)(ts.tv_sec * 1000000ULL + ts.tv_nsec / 1000);
}

rc_u64 rc_time_get_relative_us(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (rc_u64)(ts.tv_sec * 1000000ULL + ts.tv_nsec / 1000);
}

rc_s32 rc_time_msleep(rc_s64 ms)
{
    return usleep(ms * 1000);
}

rc_s32 rc_time_usleep(rc_s64 us)
{
    return usleep(us);
}
