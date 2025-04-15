// SPDX-License-Identifier: GPL-2.0
/*
 * MPU audio output implementation
 *
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd
 */
#include <string.h>
#include "rc_log.h"
#include "rc_errno.h"
#include "rc_malloc.h"
#include "rc_buffer_pool.h"
#include "rc_mpu_ao.h"

rc_s32 rc_mpu_ao_create_chn(struct rc_ao_ctx **ctx, struct rc_aio_chn_attr *attr)
{
    struct rc_mpu *ao_mpu = NULL;
    struct rc_ao_ctx *ao_ctx = NULL;
    struct rc_buffer_pool *pool = NULL;
    struct rc_ao_api *api = NULL;
    rc_s32 ret = RC_OK;

    if (!ctx || !attr)
        return RC_ERR_AO_NULL_PTR;

    ao_ctx = rc_calloc_check(sizeof(*ao_ctx), err_ret);
    rc_mpu_create(&ao_mpu, RC_MPU_TYPE_AO, RC_AO_ID_TINYALSA);
    if (!ao_mpu) {
        RC_LOGE("Unable to create mpu ao");
        goto err_ctx;
    }
    /** @todo alloc pool for get frame */
    ao_ctx->mpu = ao_mpu;
    ao_ctx->pool = pool;
    memcpy(&ao_ctx->attr, attr, sizeof(*attr));

    api = rc_ao_api_get(ao_mpu);
    if (api->init) {
        ret = api->init(ao_ctx);
        if (ret != RC_OK)
            goto err_mpu;
    }

    *ctx = ao_ctx;

    return RC_OK;
err_mpu:
    rc_mpu_destroy(ao_mpu);
err_ctx:
    rc_free(ao_ctx);
err_ret:
    return RC_ERR_AO_NOMEM;
}

rc_s32 rc_mpu_ao_destroy_chn(struct rc_ao_ctx *ctx)
{
    struct rc_ao_api *api;

    if (!ctx || !ctx->mpu)
        return RC_OK;

    api = rc_ao_api_get(ctx->mpu);
    if (ctx->pool)
        rc_buffer_pool_unref(ctx->pool);
    if (api->deinit)
        api->deinit(ctx);

    rc_mpu_destroy(ctx->mpu);
    rc_free(ctx);

    return RC_OK;
}

rc_s32 rc_mpu_ao_send_frame(struct rc_ao_ctx *ctx, struct rc_aframe *frm)
{
    struct rc_ao_api *api = rc_ao_api_get(ctx->mpu);

    if (api->send_frame)
        return api->send_frame(ctx, frm);

    return RC_ERR_AO_UNSUPPORT;
}
