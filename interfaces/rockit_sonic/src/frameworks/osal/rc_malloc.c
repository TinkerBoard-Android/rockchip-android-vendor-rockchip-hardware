// SPDX-License-Identifier: GPL-2.0
/*
 * Malloc function implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#include <string.h>
#include "rc_malloc.h"
#include "rc_os_malloc.h"

void *rc_malloc(rc_u32 size)
{
    return rc_os_malloc(size);
}

void *rc_calloc(rc_u32 size)
{
    return rc_os_calloc(size);
}

void *rc_realloc(void *ptr, rc_u32 size)
{
    return rc_os_realloc(ptr, size);
}

void rc_free(const void *addr)
{
    rc_os_free(addr);
}

void *rc_malloc_blk(rc_u32 size)
{
    return rc_os_malloc_blk(size);
}

void rc_free_blk(const void *addr)
{
    rc_os_free_blk(addr);
}

void rc_freep(void *arg)
{
    void *val;

    memcpy(&val, arg, sizeof(val));
    memcpy(arg, &(void *){ NULL }, sizeof(val));
    rc_free(val);
}

rc_s32 rc_reallocp(void *ptr, rc_s32 size)
{
    void *val;

    if (!size) {
        rc_freep(ptr);
        return 0;
    }

    memcpy(&val, ptr, sizeof(val));
    val = rc_realloc(val, size);

    if (!val) {
        rc_freep(ptr);
        return -1;
    }

    memcpy(ptr, &val, sizeof(val));
    return 0;
}

void *rc_memdup(const void *p, rc_u32 size)
{
    void *ptr = NULL;

    if (p) {
        ptr = rc_malloc(size);
        if (ptr)
            memcpy(ptr, p, size);
    }

    return ptr;
}
