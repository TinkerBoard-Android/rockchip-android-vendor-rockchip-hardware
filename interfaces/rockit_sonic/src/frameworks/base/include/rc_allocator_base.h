// SPDX-License-Identifier: GPL-2.0
/*
 * BASE allocator function header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __BASE_INCLUDE_RC_ALLOCATOR_BASE_H__
#define __BASE_INCLUDE_RC_ALLOCATOR_BASE_H__

#include "rc_type.h"
#include "rc_memory.h"

#define RC_ALLOC_FLAG_DEV_MASK      0x000000FF
#define RC_ALLOC_FLAG_OTHER_MASK    0xFFFFFF00

enum rc_alloc_flags {
    /** Continuous physical memory, same as RC_DMA_FLAG_CMA */
    RC_ALLOC_FLAG_CMA          = BIT(0),
    /** Memory Cachable, same as RC_DMA_FLAG_CACHABLE */
    RC_ALLOC_FLAG_CACHABLE     = BIT(1),
    /** Limit 32bit address, same as RC_DMA_FLAG_DMA32 */
    RC_ALLOC_FLAG_DMA32        = BIT(2),
    /** Map virtual address */
    RC_ALLOC_FLAG_MMAP         = BIT(8),
};

struct rc_alloc_cfg {
    rc_u32 size;
    rc_u32 flags;
};

struct rc_allocator_dev {
    void *dev;
};

struct rc_allocator_stub {
    rc_s32 (*init)(struct rc_allocator_dev *dev);
    void   (*deinit)(struct rc_allocator_dev *dev);

    rc_s32 (*alloc)(struct rc_allocator_dev *dev, struct rc_alloc_cfg *cfg,
                    struct rc_memory *mem);
    rc_s32 (*release)(struct rc_allocator_dev *dev, struct rc_memory *mem);
    rc_s32 (*realloc)(struct rc_allocator_dev *dev, struct rc_memory *mem, rc_u32 size);
    rc_s32 (*mmap)(struct rc_allocator_dev *dev, struct rc_memory *mem);
};

extern struct rc_allocator_stub allocator_malloc;

#endif  // __BASE_INCLUDE_RC_ALLOCATOR_BASE_H__
