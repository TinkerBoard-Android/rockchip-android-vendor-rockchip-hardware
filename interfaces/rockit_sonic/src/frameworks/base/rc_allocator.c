// SPDX-License-Identifier: GPL-2.0
/*
 * BASE allocator implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#define LOG_ID   RC_LOG_ID_FRAMEWORK
#define LOG_TAG  "rc_allocator"

#include "rc_allocator.h"
#include "rc_malloc.h"
#include "rc_log.h"

static struct rc_spinlock g_allocator_lock;
static struct rc_allocator *g_allocator[RC_ALLOC_TYPE_BUTT];

static void allocator_release(struct rc_object *obj)
{
    struct rc_allocator *allocator;

    if (!obj) {
        RC_LOGE("Attempted to release NULL allocator");
        return;
    }

    allocator = rc_obj_to_allocator(obj);
    rc_set_releasing(allocator);
    rc_deinit(allocator);

    if (allocator->stub->deinit)
        allocator->stub->deinit(&allocator->dev);
    rc_free(allocator);
}

static struct rc_allocator *allocator_create(enum rc_alloc_type type)
{
    struct rc_allocator_stub *stub = NULL;
    struct rc_allocator *allocator;

    allocator = rc_calloc_check(sizeof(*allocator), err_ret);
    switch (type) {
    case RC_ALLOC_TYPE_MALLOC:
        stub = &allocator_malloc;
        break;
    default:
        break;
    }

    if (!stub)
        goto err_alloc;

    if (rc_init(allocator, 0, allocator_release))
        goto err_alloc;

    rc_ref(allocator);
    allocator->stub = stub;
    allocator->type = type;

    return allocator;
err_alloc:
    rc_free(allocator);
err_ret:
    RC_LOGE("Failed to create allocator %d", type);
    return NULL;
}

struct rc_allocator *rc_allocator_get(enum rc_alloc_type type)
{
    rc_u64 lock_flags;

    if (g_allocator[type])
        return g_allocator[type];

    rc_spin_lock_irqsave(&g_allocator_lock, &lock_flags);
    if (g_allocator[type]) {
        rc_spin_unlock_irqrestore(&g_allocator_lock, lock_flags);
        return g_allocator[type];
    }

    g_allocator[type] = allocator_create(type);
    rc_spin_unlock_irqrestore(&g_allocator_lock, lock_flags);

    return g_allocator[type];
}

rc_s32 rc_allocator_alloc(struct rc_allocator *allocator,
                          struct rc_alloc_cfg *cfg,
                          struct rc_memory *mem)
{
    rc_s32 ret = 0;

    if (!allocator || !cfg || !mem)
        return -1;

    /** Delaying allocate memory through realloc if size is 0 */
    if (cfg->size > 0) {
        ret = allocator->stub->alloc(&allocator->dev, cfg, mem);
        if (ret)
            return ret;
    }

    rc_memory_set_size(mem, cfg->size);
    rc_memory_set_flags(mem, cfg->flags);
    rc_memory_set_allocator(mem, &allocator->obj);
    return ret;
}

static inline struct rc_allocator *allocator_get(struct rc_memory *mem)
{
    struct rc_object *obj;

    obj = rc_memory_get_allocator(mem);
    if (!obj)
        return NULL;

    return rc_obj_to_allocator(obj);
}

rc_s32 rc_allocator_release(struct rc_memory *mem)
{
    struct rc_allocator *allocator;
    rc_s32 ret = -1;

    allocator = allocator_get(mem);
    if (allocator && allocator->stub->release) {
        ret = allocator->stub->release(&allocator->dev, mem);
        if (!ret)
            rc_memory_set_size(mem, 0);
    }

    return ret;
}

rc_s32 rc_allocator_realloc(struct rc_memory *mem, rc_u32 size)
{
    struct rc_allocator *allocator;
    rc_s32 ret = -1;

    allocator = allocator_get(mem);
    if (allocator && allocator->stub->realloc) {
        ret = allocator->stub->realloc(&allocator->dev, mem, size);
        if (!ret)
            rc_memory_set_size(mem, size);
    }

    return ret;
}

rc_s32 rc_allocator_mmap(struct rc_memory *mem)
{
    struct rc_allocator *allocator;
    void *data = NULL;
    rc_u64 lock_flags;
    rc_s32 ret = -1;

    data = rc_memory_get_data(mem);
    if (data)
        return 0;

    rc_spin_lock_irqsave(&mem->lock, &lock_flags);
    data = rc_memory_get_data(mem);
    if (data) {
        rc_spin_unlock_irqrestore(&mem->lock, lock_flags);
        return 0;
    }

    allocator = allocator_get(mem);
    if (allocator && allocator->stub->mmap)
        ret = allocator->stub->mmap(&allocator->dev, mem);

    rc_spin_unlock_irqrestore(&mem->lock, lock_flags);

    return ret;
}

rc_s32 rc_entry_allocator_init(void)
{
    rc_spin_init(&g_allocator_lock);
    return 0;
}

rc_s32 rc_entry_allocator_exit(void)
{
    rc_s32 i;

    for (i = 0; i < RC_ALLOC_TYPE_BUTT; i++) {
        if (g_allocator[i]) {
            rc_unref(g_allocator[i]);
            g_allocator[i] = NULL;
        }
    }

    rc_spin_deinit(&g_allocator_lock);
    return 0;
}
