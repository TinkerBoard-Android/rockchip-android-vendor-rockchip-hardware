// SPDX-License-Identifier: GPL-2.0
/*
 * Linux userspace malloc and free implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __OSAL_LINUX_RC_ANDROID_MALLOC_H__
#define __OSAL_LINUX_RC_ANDROID_MALLOC_H__

#include <stdlib.h>
#include "rc_type.h"

static inline void *rc_os_malloc(rc_u32 size)
{
    return malloc(size);
}

static inline void *rc_os_calloc(rc_u32 size)
{
    return calloc(size, 1);
}

static inline void *rc_os_realloc(void *ptr, rc_u32 size)
{
    return realloc(ptr, size);
}

static inline void rc_os_free(const void *addr)
{
    free((void *)addr);
}

static inline void *rc_os_malloc_blk(rc_u32 size)
{
    return malloc(size);
}

static inline void rc_os_free_blk(const void *addr)
{
    free((void *)addr);
}

#endif  // __OSAL_LINUX_RC_ANDROID_MALLOC_H__
