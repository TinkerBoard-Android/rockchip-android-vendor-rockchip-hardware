// SPDX-License-Identifier: GPL-2.0
/*
 * Audio filter processor unit implementation
 *
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd
 */
#include <string.h>
#include <stdio.h>
#include "rc_log.h"
#include "rc_errno.h"
#include "rc_malloc.h"
#include "rc_mpu_af.h"

rc_s32 rc_mpu_af_create(struct rc_af_ctx **ctx, struct rc_af_attr *attr)
{
    struct rc_mpu *af_mpu = NULL;
    struct rc_af_ctx *af_ctx = NULL;
    struct rc_af_api *api = NULL;
    struct rc_buffer_pool *pool = NULL;
    struct rc_buffer_pool_cfg pcfg;
    rc_s32 ret = RC_OK;

    if (!ctx || !attr)
        return RC_ERR_AF_NULL_PTR;

    af_ctx = rc_calloc_check(sizeof(*af_ctx), err_ret);
    ret = rc_mpu_create(&af_mpu, RC_MPU_TYPE_AF, attr->type);
    if (ret != RC_OK || !af_mpu) {
        RC_LOGE("Unable to create mpu af %x", attr->type);
        ret = RC_ERR_UNSUPPORT;
        goto err_ctx;
    }

    if (attr->output_buf_cnt > 0) {
        pcfg.allocator = rc_allocator_get(RC_ALLOC_TYPE_MALLOC);
        pcfg.type = RC_BUFFER_TYPE_AFRAME;
        pcfg.initial_count = attr->output_buf_cnt;
        pcfg.max_count = attr->output_buf_cnt;
        pcfg.size = attr->output_buf_size;
        pool = rc_buffer_pool_create(&pcfg);
        if (!pool) {
            ret = RC_ERR_AF_NOMEM;
            goto err_mpu;
        }
    }

    af_ctx->mpu = af_mpu;
    af_ctx->pool = pool;
    memcpy(&af_ctx->attr, attr, sizeof(*attr));

    api = rc_af_get_api(af_mpu);
    if (api->init) {
        ret = api->init(af_ctx);
        if (ret != RC_OK)
            goto err_pool;
    }

    *ctx = af_ctx;

    return RC_OK;
err_pool:
    if (pool)
        rc_buffer_pool_unref(pool);
err_mpu:
    rc_mpu_destroy(af_mpu);
err_ctx:
    rc_free(af_ctx);
err_ret:
    return ret;
}

rc_s32 rc_mpu_af_destroy(struct rc_af_ctx *ctx)
{
    struct rc_af_api *api = NULL;

    if (!ctx || !ctx->mpu)
        return RC_OK;

    api = rc_af_get_api(ctx->mpu);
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

rc_s32 rc_mpu_af_send_frame(struct rc_af_ctx *ctx, rc_af_chn inport, struct rc_aframe *in_frm)
{
    rc_s32 ret = RC_OK;
    rc_bool eos = rc_false;
    struct rc_aframe *out_frm = NULL;
    struct rc_af_api *api = rc_af_get_api(ctx->mpu);

    if (api->send_frame) {
        return api->send_frame(ctx, inport, in_frm);
    } else if (api->process) {
        if (ctx->out_frm)
            return RC_ERR_AF_FULL;

        ret = rc_buffer_pool_request(ctx->pool, rc_pool_buf_wrapper(out_frm));
        if (ret != RC_OK)
            return RC_ERR_NOBUF;

        rc_aframe_set_length(out_frm, 0);
        rc_aframe_set_offset(out_frm, 0);
        rc_aframe_set_pts(out_frm, rc_aframe_get_pts(in_frm));
        ret = api->process(ctx, in_frm, out_frm);
        if (ret == RC_OK) {
            eos = rc_aframe_has_flag(out_frm, RC_AFRAME_FLAG_EOS);
            if (rc_aframe_get_length(out_frm) > 0 || eos)
                ctx->out_frm = out_frm;
            else
                rc_aframe_unref(out_frm);
        } else {
            rc_aframe_unref(out_frm);
        }
    }

    return ret;
}

rc_s32 rc_mpu_af_get_frame(struct rc_af_ctx *ctx, rc_af_chn out_chn, struct rc_aframe **frm)
{
    rc_s32 ret;
    struct rc_af_api *api = rc_af_get_api(ctx->mpu);

    if (api->get_frame) {
        ret = api->get_frame(ctx, out_chn, frm);
        return ret;
    } else {
        if (ctx->out_frm) {
            *frm = ctx->out_frm;
            ctx->out_frm = NULL;
            return RC_OK;
        } else {
            return RC_ERR_AF_EMPTY;
        }
    }
}

rc_s32 rc_mpu_af_release_frame(struct rc_af_ctx *ctx, rc_af_chn out_chn, struct rc_aframe *frm)
{
    (void)ctx;
    (void)out_chn;

    rc_aframe_unref(frm);
    return RC_OK;
}


rc_s32 rc_mpu_af_contorl(struct rc_af_ctx *ctx, rc_s32 cmd, void *args)
{
    rc_s32 ret = 0;
    struct rc_af_api *api = rc_af_get_api(ctx->mpu);

    if (api->control)
        ret = api->control(ctx, cmd, args);

    return ret;
}
