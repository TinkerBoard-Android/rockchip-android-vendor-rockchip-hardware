// SPDX-License-Identifier: GPL-2.0
/*
 * Log system function implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#include <stdio.h>
#include <stdarg.h>
#include "rc_env.h"
#include "rc_log.h"
#include "rc_common.h"
#include "android/rc_ard_log.h"

#define RC_LOG_LEVEL_DEFAULT RC_LOG_DEBUG

struct rc_log_category {
    const char *name;
    rc_s32      level;
};

static struct rc_log_category g_log_category[RC_LOG_ID_BITS];

static rc_bool g_log_init = rc_false;

static void rc_log_init(void)
{
    rc_u32 i = 0;
    rc_u32 env_value = 0;
    rc_u32 env_log_id = 0;
    rc_u8  env_log_level = 0;

    rc_env_get_u32(RC_LOG_ENV_TAG, &env_value, RC_LOG_LEVEL_DEFAULT);
    env_log_level = env_value & RC_LOG_LEVEL_MASK;
    env_log_id = env_value >> RC_LOG_LEVEL_BITS;

    if (env_log_id == RC_LOG_PRINT_ALL) {
        for (i = 0; i < rc_array_elems(g_log_category); i++)
            g_log_category[i].level = env_log_level;
    } else {
        for (i = 0; i < rc_array_elems(g_log_category); i++) {
            if (env_log_id & (1 << i))
                g_log_category[i].level = env_log_level;
            else
                g_log_category[i].level = RC_LOG_LEVEL_DEFAULT;
        }
    }
    // TODO: external log level

    g_log_init = rc_true;
}

void rc_log(rc_s32 level, rc_u32 id, const char *tag, const char *fmt,
                const char *fname, const rc_u32 row, ...)
{
    if (!g_log_init)
        rc_log_init();

    if (id >= RC_LOG_ID_BUTT)
        return;

    if (g_log_category[id].level < level)
        return;

    va_list args;

    va_start(args, row);
    rc_os_log(level, tag, fmt, fname, row, args);
    va_end(args);
}

rc_s32 rc_log_set_level(rc_u32 id, rc_s32 level)
{
    if (level > RC_LOG_VERBOSE || id >= RC_LOG_ID_BUTT)
        return -1;

    g_log_category[id].level = level;

    return 0;
}
