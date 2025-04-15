// SPDX-License-Identifier: GPL-2.0
/*
 * BASE allocator function header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __BASE_INCLUDE_RC_ALLOCATOR_H__
#define __BASE_INCLUDE_RC_ALLOCATOR_H__

#include "rc_object.h"
#include "rc_allocator_base.h"

#define rc_obj_to_allocator(p) rc_container_of(p, struct rc_allocator, obj)

enum rc_alloc_type {
    RC_ALLOC_TYPE_DMA,
    RC_ALLOC_TYPE_MALLOC,
    RC_ALLOC_TYPE_BUTT,
};

struct rc_allocator {
    struct rc_object obj;
    enum rc_alloc_type type;
    struct rc_allocator_dev dev;
    struct rc_allocator_stub *stub;
};

struct rc_allocator *rc_allocator_get(enum rc_alloc_type type);

rc_s32 rc_allocator_alloc(struct rc_allocator *allocator,
                          struct rc_alloc_cfg *cfg,
                          struct rc_memory *mem);
rc_s32 rc_allocator_release(struct rc_memory *mem);
rc_s32 rc_allocator_realloc(struct rc_memory *mem, rc_u32 size);
rc_s32 rc_allocator_mmap(struct rc_memory *mem);

rc_s32 rc_entry_allocator_init(void);
rc_s32 rc_entry_allocator_exit(void);

#endif  // __BASE_INCLUDE_RC_ALLOCATOR_H__
