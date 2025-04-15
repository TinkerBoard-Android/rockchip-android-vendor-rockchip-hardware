// SPDX-License-Identifier: GPL-2.0
/*
 * System entry initialization implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#include "rc_log.h"
#include "rc_thread.h"
#include "rc_entry.h"
#include "rc_entry_core.h"

#define AUTO_LOADER __attribute__((constructor))

static rc_bool g_entry_inited = rc_false;

static inline void entry_once_init(void)
{
    if (g_entry_inited)
        return;

    RC_LOGD("initialize on TID %d", rc_thread_self());
    g_entry_inited = rc_true;
    rc_entry_core_init();
}

rc_s32 rc_entry_init(void)
{
    static struct rc_thread thread = RC_THREAD_ONCE_INIT;

    rc_thread_once(&thread, entry_once_init);
    return 0;
}

rc_s32 rc_entry_exit(void)
{
    if (!g_entry_inited)
        return 0;

    rc_entry_core_exit();
    g_entry_inited = rc_false;

    return 0;
}

AUTO_LOADER void entry_static_init(void)
{
    rc_entry_init();
}
