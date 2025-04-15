// SPDX-License-Identifier: GPL-2.0
/*
 * BASE object implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#define LOG_ID   RC_LOG_ID_FRAMEWORK
#define LOG_TAG  "rc_object"

#include "rc_object.h"
#include "rc_malloc.h"
#include "rc_log.h"
#include "rc_spinlock.h"

#define MAX_REF_COUNT   256

rc_s32 rc_object_init(struct rc_object *obj, rc_u32 flags, obj_releasefunc_t release)
{
    obj->id = -1;
    obj->flags = flags | RC_FLAG_VALID;
    obj->release = release;

    if (rc_rcu_init(&obj->rcu))
        goto err_ret;
    if (rc_atomic_init(&obj->ref_cnt, 0))
        goto err_rcu;

    return 0;
err_rcu:
    rc_rcu_deinit(&obj->rcu);
err_ret:
    return -1;
}

void rc_object_deinit(struct rc_object *obj)
{
    RC_WARN_ON(rc_object_refcnt(obj));

    rc_object_clear_valid(obj);
    rc_atomic_deinit(&obj->ref_cnt);
    rc_rcu_deinit(&obj->rcu);
}

struct rc_object *rc_object_ref(struct rc_object *obj)
{
    rc_atomic_inc(&obj->ref_cnt);

    return obj;
}

rc_bool rc_object_ref_if_unused(struct rc_object *obj)
{
    return rc_atomic_set_if(&obj->ref_cnt, 1, 0);
}

void rc_object_unref(struct rc_object *obj)
{
    if (obj == NULL)
        return;

    if (!rc_object_refcnt(obj)) {
        RC_LOGE("Multiple unref object(%d)", obj->id);
        return;
    }

    if (rc_atomic_dec_return(&obj->ref_cnt))
        return;

    if (obj->release)
        obj->release(obj);
}

rc_s32 rc_entry_object_init(void)
{
    return 0;
}

rc_s32 rc_entry_object_exit(void)
{
    return 0;
}
