// SPDX-License-Identifier: GPL-2.0
/*
 * BASE object function header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __BASE_INCLUDE_RC_OBJECT_H__
#define __BASE_INCLUDE_RC_OBJECT_H__

#include "rc_rcu.h"
#include "rc_atomic.h"

/** Available for access */
#define RC_FLAG_VALID            (1 << 0)
/** A Global object have a ID */
#define RC_FLAG_GLOBAL           (1 << 1)
/** Object relasing */
#define RC_FLAG_RELEASING        (1 << 2)
/** The end of internal flags */
#define RC_FLAG_BUTT             (1 << 10)
/** Custom define flags */
#define RC_FLAG_CUSTOM(n)        (RC_FLAG_BUTT << (n))

struct rc_object;
typedef void (*obj_releasefunc_t)(struct rc_object *obj);

struct rc_object {
    /** Object unique identifier */
    rc_s32 id;
    /** Object flags */
    rc_u32 flags;
    /** Object reference counter */
    struct rc_atomic ref_cnt;
    /** Object write/read protect */
    struct rc_rcu rcu;
    /** Release callback when ref_cnt becomes 0 */
    obj_releasefunc_t release;
};

#define rc_id(o) ((o)->obj.id)
#define rc_flags(o) ((o)->obj.flags)

/** Object reference count manager */
#define rc_ref(o)                     \
    ({                                \
        if (o)                        \
            rc_object_ref(&(o)->obj); \
        o;                            \
    })
#define rc_ref_if_unused(o) rc_object_ref_if_unused(&(o)->obj)
#define rc_unref(o) rc_object_unref(&(o)->obj)
#define rc_refcnt(o) rc_object_refcnt(&(o)->obj)

/** Object init/deinit */
#define rc_init(o, flag, release) rc_object_init(&(o)->obj, flag, release)
#define rc_deinit(o) rc_object_deinit(&(o)->obj)

/** Object flags manager */
#define rc_object_has_flag(o, f) ((o)->flags & (f))
#define rc_object_set_flag(o, f) ((o)->flags |= (f))
#define rc_object_clear_flag(o, f) ((o)->flags &= ~(f))

#define rc_obj_flag_helper(flag, name)                                \
    static inline rc_s32 rc_object_##name(struct rc_object *obj)      \
    { return !!rc_object_has_flag(obj, RC_FLAG_##flag); }             \
    static inline void rc_object_set_##name(struct rc_object *obj)    \
    { rc_object_set_flag(obj, RC_FLAG_##flag); }                      \
    static inline void rc_object_clear_##name(struct rc_object *obj)  \
    { rc_object_clear_flag(obj, RC_FLAG_##flag); }                    \

#define rc_flag_helper(type, flag, name)                              \
    static inline rc_s32 rc_##type##_##name(struct rc_##type *o)      \
    { return !!rc_object_has_flag(&o->obj, RC_FLAG_##flag); }         \
    static inline void rc_##type##_set_##name(struct rc_##type *o)    \
    { rc_object_set_flag(&o->obj, RC_FLAG_##flag); }                  \
    static inline void rc_##type##_clear_##name(struct rc_##type *o)  \
    { rc_object_clear_flag(&o->obj, RC_FLAG_##flag); }                \

rc_obj_flag_helper(VALID, valid);
rc_obj_flag_helper(GLOBAL, global);
rc_obj_flag_helper(RELEASING, releasing);

#define rc_valid(o) rc_object_valid(&(o)->obj)
#define rc_set_valid(o) rc_object_set_valid(&(o)->obj)
#define rc_clear_valid(o) rc_object_clear_valid(&(o)->obj)
#define rc_set_global(o) rc_object_global(&(o)->obj)
#define rc_set_releasing(o) rc_object_set_releasing(&(o)->obj)
#define rc_releasing(o) rc_object_releasing(&(o)->obj)
#define rc_can_access(o) ((rc_flags(o) & (RC_FLAG_VALID | RC_FLAG_RELEASING)) == RC_FLAG_VALID)

/** Object access lock protect */
#define rc_begin_access(o) ({                 \
    typeof(o) __tmp;                          \
    rc_rcu_read_lock(&((o)->obj.rcu));        \
    __tmp = o;                                \
    if (!__tmp || !rc_can_access(__tmp)) {    \
        rc_rcu_read_unlock(&((o)->obj.rcu));  \
        __tmp = NULL;                         \
    }                                         \
    __tmp;                                    \
})
#define rc_end_access(o) rc_rcu_read_unlock(&((o)->obj.rcu))
#define rc_call_sync(o, call, opaque) rc_rcu_call(&((o)->obj.rcu), call, opaque)

/**
 * @brief Initialize an object with specified flags and release function
 *
 * @details This function initializes the object structure with the specified
 *  flags and release function.
 *
 * @param obj: Pointer to the object structure to be initialized
 * @param flags: Flags to be set for the object
 * @param release: Function pointer to the release function of the object
 * @return Return code indicating success or failure
 *  - 0: Success
 *  - Negative value on failure
 */
rc_s32 rc_object_init(struct rc_object *obj, rc_u32 flags, obj_releasefunc_t release);

/**
 * @brief Deinitialize the object
 *
 * @details This function deinitializes the specified object
 *
 * @param obj: Pointer to the object structure to be deinitialized
 */
void rc_object_deinit(struct rc_object *obj);

/**
 * @brief Increment the reference count of an object
 *
 * @details This function increments the reference count of the specified object
 *
 * @param obj: Pointer to the object whose reference count is to be incremented
 * @return Pointer to the object
 */
struct rc_object *rc_object_ref(struct rc_object *obj);

/**
 * @brief Increment the reference count of an object if it is currently unused
 *
 * @details This function increments the reference count of the specified object
 *  only if the object is currently unused.
 *
 * @param obj: Pointer to the object whose reference count is to be incremented
 * @return Boolean value indicating whether the reference count was incremented
 */
rc_bool rc_object_ref_if_unused(struct rc_object *obj);

/**
 * @brief Decrement the reference count of an object
 *
 * @details This function decrements the reference count of the specified object.
 *  If the reference count reaches zero, the object may be destroyed.
 *
 * @param obj: Pointer to the object whose reference count is to be decremented
 */
void rc_object_unref(struct rc_object *obj);

/**
 * @brief Get the reference count of an object
 *
 * @details This function returns the current reference count of the specified object
 *
 * @param obj: Pointer to the object whose reference count is to be retrieved
 * @return The reference count of the object
 */
static inline rc_s32 rc_object_refcnt(struct rc_object *obj)
{
    return rc_atomic_read(&obj->ref_cnt);
}

/**
 * @brief Initialize the object entry
 *
 * @details This function initializes the object entry and performs the initialization
 *  of associated global variables used internally. It may set up global variables,
 *  allocate resources, or perform other initialization tasks for the object entry.
 *
 * @return Return code indicating success or failure
 *  - 0: Success
 *  - Negative value on failure
 */
rc_s32 rc_entry_object_init(void);

/**
 * @brief Deinitialize the object entry
 *
 * @details This function deinitializes the object entry and performs the cleanup of
 *  associated global variables used internally. It may release resources, perform
 *  cleanup tasks, or reset global variables used by the object entry.
 *
 * @return Return code indicating success or failure
 *  - 0: Success
 *  - Negative value on failure
 */
rc_s32 rc_entry_object_exit(void);

#endif  // __BASE_INCLUDE_RC_OBJECT_H__
