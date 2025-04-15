// SPDX-License-Identifier: GPL-2.0
/*
 * MPU audio input implementation
 *
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd
 */
#include <string.h>
#include "rc_log.h"
#include "rc_errno.h"
#include "rc_malloc.h"
#include "rc_buffer_pool.h"
#include "rc_mpu_ai.h"

rc_s32 rc_mpu_ai_create_chn(struct rc_ai_ctx **ctx, struct rc_aio_chn_attr *attr)
{
    struct rc_mpu *ai_mpu = NULL;
    struct rc_ai_ctx *ai_ctx = NULL;
    struct rc_buffer_pool *pool = NULL;
    struct rc_ai_api *api = NULL;
    rc_s32 ret = RC_OK;
    struct rc_buffer_pool_cfg pcfg;

    if (!ctx || !attr)
        return RC_ERR_AI_NULL_PTR;

    ai_ctx = rc_calloc_check(sizeof(*ai_ctx), err_ret);
    rc_mpu_create(&ai_mpu, RC_MPU_TYPE_AI, RC_AI_ID_TINYALSA);
    if (!ai_mpu) {
        RC_LOGE("Unable to create mpu ai");
        goto err_ctx;
    }

    /** @todo alloc pool for get frame */
    if (attr->output_buf_cnt > 0) {
        pcfg.allocator = rc_allocator_get(RC_ALLOC_TYPE_MALLOC);
        pcfg.type = RC_BUFFER_TYPE_AFRAME;
        pcfg.initial_count = attr->output_buf_cnt;
        pcfg.max_count = attr->output_buf_cnt;
        pcfg.size = attr->output_buf_size;
        pool = rc_buffer_pool_create(&pcfg);
        if (!pool) {
            ret = RC_ERR_AI_NOMEM;
            goto err_mpu;
        }
    }

    ai_ctx->mpu = ai_mpu;
    ai_ctx->pool = pool;
    memcpy(&ai_ctx->attr, attr, sizeof(*attr));

    api = rc_ai_api_get(ai_mpu);
    if (api->init) {
        ret = api->init(ai_ctx);
        if (ret != RC_OK)
            goto err_mpu;
    }

    *ctx = ai_ctx;

    return RC_OK;
err_mpu:
    rc_mpu_destroy(ai_mpu);
err_ctx:
    rc_free(ai_ctx);
err_ret:
    return RC_ERR_AI_NOMEM;
}

rc_s32 rc_mpu_ai_destroy_chn(struct rc_ai_ctx *ctx)
{
    struct rc_ai_api *api;

    if (!ctx || !ctx->mpu)
        return RC_OK;

    api = rc_ai_api_get(ctx->mpu);
    if (api->deinit)
        api->deinit(ctx);

    if (ctx->out_frm) {
        rc_aframe_unref(ctx->out_frm);
        ctx->out_frm = NULL;
    }

    if (ctx->pool)
        rc_buffer_pool_unref(ctx->pool);

    rc_mpu_destroy(ctx->mpu);
    rc_free(ctx);

    return RC_OK;
}

rc_s32 rc_mpu_ai_get_frame(struct rc_ai_ctx *ctx, struct rc_aframe **frm)
{
    rc_s32 ret = RC_ERR_AI_UNSUPPORT;
    struct rc_aframe *out_frm = NULL;
    struct rc_ai_api *api = rc_ai_api_get(ctx->mpu);

    if (api->get_frame) {
        ret = rc_buffer_pool_request(ctx->pool, rc_pool_buf_wrapper(out_frm));
        if (ret != RC_OK) {
            *frm = NULL;
            return RC_ERR_AI_NO_BUFF;
        }

        ret = api->get_frame(ctx, out_frm);
        if (ret == RC_OK) {
            *frm = out_frm;
        } else {
            rc_aframe_unref(out_frm);
            *frm = NULL;
        }
    }

    return ret;
}

rc_s32 rc_mpu_ai_release_frame(struct rc_ai_ctx *ctx, struct rc_aframe *frm)
{
    (void)ctx;

    rc_aframe_unref(frm);
    return RC_OK;
}
