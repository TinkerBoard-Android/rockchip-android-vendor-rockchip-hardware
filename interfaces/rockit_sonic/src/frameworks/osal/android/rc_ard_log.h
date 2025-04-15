// SPDX-License-Identifier: GPL-2.0
/*
 * Android log system implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __OSAL_ANDROID_RC_ARD_LOG_H__
#define __OSAL_ANDROID_RC_ARD_LOG_H__

#include <unistd.h>
#include <stdarg.h>
#include <stdio.h>
#include <android/log.h>
#include "rc_log.h"

#define MAX_LINE_LEN 256

static const int g_android_level[] = {
    ANDROID_LOG_FATAL,
    ANDROID_LOG_FATAL,
    ANDROID_LOG_ERROR,
    ANDROID_LOG_WARN,
    ANDROID_LOG_INFO,
    ANDROID_LOG_DEBUG,
    ANDROID_LOG_VERBOSE,
};

static inline void rc_os_log(rc_s32 level, const char *tag, const char *fmt,
            const char *fname, const rc_u32 row, va_list args)
{
    char line[MAX_LINE_LEN];

    snprintf(line, MAX_LINE_LEN, "[%.18s: %d] %s", fname, row, fmt);
    __android_log_print(g_android_level[level], tag, line, args);
}

#endif  // __OSAL_ANDROID_RC_ARD_LOG_H__
