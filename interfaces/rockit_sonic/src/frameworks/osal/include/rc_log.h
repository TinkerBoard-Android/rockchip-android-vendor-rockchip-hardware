// SPDX-License-Identifier: GPL-2.0
/*
 * OSAL log system function header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __OSAL_INCLUDE_RC_LOG_H__
#define __OSAL_INCLUDE_RC_LOG_H__

#include "rc_type.h"
#include "rc_log_def.h"

#ifdef CONFIG_OS_ANDROID
#include <utils/Log.h>
#endif

#define RC_LOG_PRINT      0   /** print                     */
#define RC_LOG_FATAL      1   /** fatal error               */
#define RC_LOG_ERR        2   /** error conditions          */
#define RC_LOG_WARN       3   /** warning conditions        */
#define RC_LOG_INFO       4   /** informational             */
#define RC_LOG_DEBUG      5   /** debug-level messages      */
#define RC_LOG_VERBOSE    6   /** verbose                   */

#ifndef LOG_ID
#define LOG_ID            0
#endif
#ifndef LOG_TAG
#define LOG_TAG           "rockit"
#endif

#ifdef CONFIG_ENABLE_LOG
    #define RC_TRACE(level, fmt, ...)                       \
            rc_log(level, LOG_ID, LOG_TAG, fmt,             \
                   __FUNCTION__, __LINE__, ##__VA_ARGS__)
#else
    #define RC_TRACE(level, fmt, ...)
#endif


#ifdef CONFIG_OS_ANDROID
#define RC_LOGX                ALOGV
#define RC_LOGE                ALOGE
#define RC_LOGW                ALOGW
#define RC_LOGI                ALOGI
#define RC_LOGD                ALOGD
#define RC_LOGV                ALOGV
#else
#define RC_LOGX                RC_TRACE
#define RC_LOGE(fmt, ...)      RC_TRACE(RC_LOG_ERR,     fmt, ##__VA_ARGS__)
#define RC_LOGW(fmt, ...)      RC_TRACE(RC_LOG_WARN,    fmt, ##__VA_ARGS__)
#define RC_LOGI(fmt, ...)      RC_TRACE(RC_LOG_INFO,    fmt, ##__VA_ARGS__)
#define RC_LOGD(fmt, ...)      RC_TRACE(RC_LOG_DEBUG,   fmt, ##__VA_ARGS__)
#define RC_LOGV(fmt, ...)      RC_TRACE(RC_LOG_VERBOSE, fmt, ##__VA_ARGS__)
#endif

#define RC_LOGI_IF(condition, fmt, ...)                         \
    do {                                                        \
        if (condition)                                          \
            RC_TRACE(RC_LOG_INFO,    fmt, ##__VA_ARGS__);       \
    } while (0)

#define RC_WARN_ON(condition)                                   \
    do {                                                        \
        if (condition)                                          \
            RC_LOGW("WARNING: Condition (%s) is true at %s:%d", \
                    #condition, __FILE__, __LINE__);            \
    } while (0)

void rc_log(rc_s32 level, rc_u32 id, const char *tag, const char *fmt,
                const char *fname, const rc_u32 row, ...);
rc_s32 rc_log_set_level(rc_u32 id, rc_s32 level);

#endif  // __OSAL_INCLUDE_RC_LOG_H__
