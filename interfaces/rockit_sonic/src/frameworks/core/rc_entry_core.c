// SPDX-License-Identifier: GPL-2.0
/*
 * Framework core entry initialization implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#include "rc_object.h"
#include "rc_entry_core.h"
#include "rc_allocator.h"

rc_s32 rc_entry_core_init(void)
{
    rc_entry_object_init();
    rc_entry_allocator_init();

    return 0;
}

rc_s32 rc_entry_core_exit(void)
{
    rc_entry_allocator_exit();
    rc_entry_object_exit();

    return 0;
}
