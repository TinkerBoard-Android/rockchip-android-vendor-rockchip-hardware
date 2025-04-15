// SPDX-License-Identifier: GPL-2.0
/*
 * Base memory implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#define LOG_ID   RC_LOG_ID_FRAMEWORK
#define LOG_TAG  "rc_memory"

#include "rc_memory.h"
#include "rc_malloc.h"
#include "rc_log.h"
#include "rc_allocator.h"

static void rc_memory_release(struct rc_object *obj)
{
    struct rc_memory *memory;

    if (!obj) {
        RC_LOGE("Attempted to release NULL memory");
        return;
    }

    memory = rc_obj_to_memory(obj);
    if (memory->allocator)
        rc_allocator_release(memory);

    rc_set_releasing(memory);
    rc_deinit(memory);
    rc_spin_deinit(&memory->lock);
    rc_free(memory);
}

struct rc_memory *rc_memory_create(void)
{
    struct rc_memory *memory;

    memory = rc_calloc_check(sizeof(*memory), err_ret);
    if (rc_init(memory, 0, rc_memory_release))
        goto err_mem;

    if (rc_spin_init(&memory->lock))
        goto err_deinit;

    rc_memory_ref(memory);
    memory->fd = -1;

    return memory;
err_deinit:
    rc_deinit(memory);
err_mem:
    rc_free(memory);
err_ret:
    RC_LOGE("Failed to create memory");
    return NULL;
}
