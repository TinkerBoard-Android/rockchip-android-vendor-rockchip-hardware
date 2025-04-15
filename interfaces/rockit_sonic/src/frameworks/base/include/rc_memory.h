// SPDX-License-Identifier: GPL-2.0
/*
 * Base memory function header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __BASE_INCLUDE_RC_MEMORY_H__
#define __BASE_INCLUDE_RC_MEMORY_H__

#include "rc_object.h"
#include "rc_spinlock.h"

#define rc_obj_to_memory(p) rc_container_of(p, struct rc_memory, obj)
#define rc_memory_ref(p)    rc_ref(p)
#define rc_memory_unref(p)  rc_unref(p)

#define rc_accessor_helper(otype, type, field)                                \
    static inline type rc_##otype##_get_##field(const struct rc_##otype *o)   \
    { return (o)->field; }                                                    \
    static inline void rc_##otype##_set_##field(struct rc_##otype *o, type v) \
    { (o)->field = v; }

struct rc_memory {
    struct rc_object obj;
    struct rc_object *allocator;
    struct rc_spinlock lock;
    void *data;
    rc_s32 fd;
    rc_u32 size;
    rc_u32 flags;
    rc_u64 phys_addr;
};

struct rc_memory *rc_memory_create(void);

rc_accessor_helper(memory, rc_s32, fd)
rc_accessor_helper(memory, void *, data)
rc_accessor_helper(memory, rc_u32, size)
rc_accessor_helper(memory, rc_u32, flags)
rc_accessor_helper(memory, rc_u64, phys_addr)
rc_accessor_helper(memory, struct rc_object *, allocator)

#endif  // __BASE_INCLUDE_RC_MEMORY_H__
