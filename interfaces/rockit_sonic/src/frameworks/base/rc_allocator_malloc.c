// SPDX-License-Identifier: GPL-2.0
/*
 * BASE malloc allocator implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#include "rc_allocator_base.h"
#include "rc_malloc.h"

static rc_s32 allocator_malloc_alloc(struct rc_allocator_dev *dev,
                                     struct rc_alloc_cfg *cfg,
                                     struct rc_memory *mem)
{
    (void)dev;
    void *data = NULL;

    data = rc_malloc_check(cfg->size, err_ret);
    rc_memory_set_data(mem, data);

    return 0;
err_ret:
    return -1;
}

static rc_s32 allocator_malloc_release(struct rc_allocator_dev *dev,
                                       struct rc_memory *mem)
{
    (void)dev;
    void *data;

    data = rc_memory_get_data(mem);
    if (data) {
        rc_free(data);
        rc_memory_set_data(mem, NULL);
    }

    return 0;
}

static rc_s32 allocator_malloc_realloc(struct rc_allocator_dev *dev,
                                       struct rc_memory *mem, rc_u32 size)
{
    (void)dev;
    void *data = NULL;

    data = rc_memory_get_data(mem);
    if (!data)
        data = rc_malloc(size);
    else
        data = rc_realloc(data, size);

    if (!data)
        return -1;

    rc_memory_set_data(mem, data);
    return 0;
}

struct rc_allocator_stub allocator_malloc = {
    .init = NULL,
    .deinit = NULL,
    .alloc = allocator_malloc_alloc,
    .release = allocator_malloc_release,
    .realloc = allocator_malloc_realloc,
    .mmap = NULL,
};
