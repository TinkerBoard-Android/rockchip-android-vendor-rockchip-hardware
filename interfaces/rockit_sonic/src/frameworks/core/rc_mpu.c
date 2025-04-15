// SPDX-License-Identifier: GPL-2.0
/*
 * MPU(Media Process Unit) implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#define LOG_ID   RC_LOG_ID_FRAMEWORK
#define LOG_TAG  "rc_mpu"

#include "rc_malloc.h"
#include "rc_errno.h"
#include "rc_log.h"
#include "rc_mpu.h"
#include "rc_mpu_list.h"

static rc_s32 mpu_create(struct rc_mpu **mpu, const struct rc_mpu_stub *stub)
{
    struct rc_mpu *mproc = NULL;

    mproc = rc_calloc_check(sizeof(*mproc), err_ret);
    if (stub->priv_data_size)
        mproc->priv_data = rc_calloc_check(stub->priv_data_size, err_mpu);
    else
        mproc->priv_data = NULL;

    mproc->stub = stub;
    *mpu = mproc;

    return RC_OK;
err_mpu:
    rc_free(mproc);
err_ret:
    return RC_ERR_NOMEM;
}

rc_s32 rc_mpu_create(struct rc_mpu **mpu, enum rc_mpu_type type, rc_s32 id)
{
    const struct rc_mpu_stub *stub = NULL;

    stub = rc_mpu_find(type, id);
    if (!stub) {
        RC_LOGE("Unable to find mpu id %d", id);
        return RC_ERR_ILLEGAL_PARAM;
    }

    return mpu_create(mpu, stub);
}

void rc_mpu_destroy(struct rc_mpu *mpu)
{
    if (!mpu || !mpu->stub)
        return;

    rc_safe_free(mpu->priv_data);

    rc_free(mpu);
}
