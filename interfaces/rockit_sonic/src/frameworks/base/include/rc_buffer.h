// SPDX-License-Identifier: GPL-2.0
/*
 * Base buffer function header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __BASE_INCLUDE_RC_BUFFER_H__
#define __BASE_INCLUDE_RC_BUFFER_H__

#include "rc_object.h"
#include "rc_list.h"
#include "rc_memory.h"

#define rc_to_buffer(p)     ((struct rc_buffer *)&((p)->buf))
#define rc_obj_to_buffer(p) rc_container_of(p, struct rc_buffer, obj)
#define rc_buffer_ref(p)    rc_ref(p)
#define rc_buffer_unref(p)  rc_unref(p)
#define rc_buffer_unref_safe(p) \
    { if (p) { rc_unref(p); (p) = NULL; } }

/** The first 8 bits are used to define common flags */
#define RC_BUFFER_FLAG_EOS         (1 << 0)
/** The buffer is read-only */
#define RC_BUFFER_FLAG_READONLY    (1 << 1)
/** The buffer should not be freed */
#define RC_BUFFER_FLAG_NO_FREE     (1 << 2)
/** The buffer should not be reallocated */
#define RC_BUFFER_FLAG_NO_REALLOC  (1 << 3)
#define RC_BUFFER_FLAG_BUTT        (1 << 8)
#define RC_BUFFER_FLAG_CUSTOM(n)   (RC_BUFFER_FLAG_BUTT << (n))

#define rc_mem_accessor_helper(otype, type, field)                            \
    static inline type rc_##otype##_get_##field(const struct rc_##otype *o)   \
    { return (o)->mem->field; }

#define rc_buf_accessor_helper(otype, type, field)                            \
    static inline type rc_##otype##_get_##field(const struct rc_##otype *o)   \
    { return rc_buffer_get_##field(&(o)->buf); }                              \
    static inline void rc_##otype##_set_##field(struct rc_##otype *o, type v) \
    { rc_buffer_set_##field(&(o)->buf, v); }

#define rc_buf_get_accessor_helper(otype, type, field)                        \
    static inline type rc_##otype##_get_##field(const struct rc_##otype *o)   \
    { return rc_buffer_get_##field(&(o)->buf); }

#define rc_buf_realloc_helper(otype)                                          \
    static inline rc_s32 rc_##otype##_realloc(struct rc_##otype *o,           \
                                              rc_u32 size)                    \
    { return rc_buffer_realloc(&(o)->buf, size); }

#define rc_buf_flag_helper(otype, field)                                        \
    static inline void rc_##otype##_add_flag(struct rc_##otype *o, rc_u32 f)    \
    { ((o)->field |= (f)); }                                                    \
    static inline void rc_##otype##_clr_flag(struct rc_##otype *o, rc_u32 f)    \
    { ((o)->field &= ~(f)); }                                                   \
    static inline rc_bool rc_##otype##_has_flag(struct rc_##otype *o, rc_u32 f) \
    { return !!((o)->field & (f)); }

#define rc_buf_accessors_helper(otype)                     \
    rc_buf_get_accessor_helper(otype, rc_s32, fd)          \
    rc_buf_get_accessor_helper(otype, rc_u64, phys_addr)   \
    rc_buf_get_accessor_helper(otype, rc_u32, flags)       \
    rc_buf_accessor_helper(otype, void *, data)            \
    rc_buf_accessor_helper(otype, rc_u32, size)            \
    rc_buf_accessor_helper(otype, rc_u32, length)          \
    rc_buf_accessor_helper(otype, rc_u32, offset)          \
    rc_buf_accessor_helper(otype, rc_u32, index)           \
    rc_buf_accessor_helper(otype, rc_u64, owner_id)        \
    rc_buf_realloc_helper(otype)                           \
    rc_buf_flag_helper(otype, buf.flags)

struct rc_buffer;
struct rc_buffer_watcher;
typedef void (*data_freefunc_t)(void *);
typedef rc_s32 (*buf_reusefunc_t)(struct rc_buffer *buf, void *opaque);
typedef void (*buf_watchfunc_t)(struct rc_buffer *buf,
                                struct rc_buffer_watcher *watcher);

struct rc_buffer_user {
    buf_reusefunc_t reuse;
    void *opaque;
};

struct rc_buffer_watcher {
    rc_bool notify_once;
    buf_watchfunc_t notify;
    struct rc_list_head list;
    void *opaque;
};

enum rc_buffer_type {
    RC_BUFFER_TYPE_BASE    = 0,
    RC_BUFFER_TYPE_VPACKET = 1,
    RC_BUFFER_TYPE_VFRAME  = 2,
    RC_BUFFER_TYPE_APACKET = 3,
    RC_BUFFER_TYPE_AFRAME  = 4,
    RC_BUFFER_TYPE_SPACKET = 5,
    RC_BUFFER_TYPE_BUTT
};

struct rc_buffer {
    struct rc_object obj;
    struct rc_memory *mem;
    struct rc_list_head list;
    struct rc_buffer_user user;
    struct rc_list_head watchers;
    struct rc_spinlock lock;
    enum rc_buffer_type type;
    rc_u32 mem_offset;
    rc_u32 size;
    rc_u32 length;
    rc_u32 offset;
    /** stream index for apacket/vpacket */
    rc_s32 index;
    rc_u32 flags;
    rc_u64 owner_id;
    void *user_data;
    data_freefunc_t user_data_fcb;
};

/** These interfaces are provided for subtype calls */
rc_s32 rc_buffer_base_init(struct rc_buffer *buf, struct rc_memory *mem,
                           rc_u32 offset, rc_u32 size);
void rc_buffer_base_deinit(struct rc_buffer *buf);
void rc_buffer_base_reset(struct rc_buffer *buf);
void rc_buffer_base_scopy(struct rc_buffer *dst, struct rc_buffer *src);

/** The following interface is buffer's external public interface */
struct rc_buffer *rc_buffer_create_with_blk(struct rc_memory *mem,
                                            rc_u32 offset, rc_u32 size);
struct rc_buffer *rc_buffer_create(struct rc_memory *mem);
struct rc_buffer *rc_buffer_clone(struct rc_buffer *buf);
void rc_buffer_release(struct rc_object *obj);

rc_s32 rc_buffer_realloc(struct rc_buffer *buf, rc_u32 size);
void rc_buffer_set_range(struct rc_buffer *buf, rc_u32 offset, rc_u32 length);
void rc_buffer_set_user(struct rc_buffer *buf, struct rc_buffer_user *user);
void rc_buffer_add_watcher(struct rc_buffer *buf, struct rc_buffer_watcher *watcher);
void rc_buffer_del_watcher(struct rc_buffer *buf, struct rc_buffer_watcher *watcher);

void  rc_buffer_set_user_data(struct rc_buffer *buf, void *user_data, data_freefunc_t fcb);
void *rc_buffer_get_user_data(const struct rc_buffer *buf);
void  rc_buffer_set_data(const struct rc_buffer *buf, void *data);
void *rc_buffer_get_data(const struct rc_buffer *buf);
rc_u32 rc_buffer_get_flags(const struct rc_buffer *buf);

rc_mem_accessor_helper(buffer, rc_s32, fd)
rc_mem_accessor_helper(buffer, rc_u64, phys_addr)
rc_mem_accessor_helper(buffer, struct rc_object *, allocator)
rc_accessor_helper(buffer, rc_u32, size)
rc_accessor_helper(buffer, rc_u32, length)
rc_accessor_helper(buffer, rc_u32, offset)
rc_accessor_helper(buffer, rc_s32, index)
rc_accessor_helper(buffer, rc_u64, owner_id)
rc_accessor_helper(buffer, enum rc_buffer_type, type)
rc_buf_flag_helper(buffer, flags)

#endif  // __BASE_INCLUDE_RC_BUFFER_H__
