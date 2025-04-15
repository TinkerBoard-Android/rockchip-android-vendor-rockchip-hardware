/*
 * Copyright (C) 2025 Rockchip Electronics Co., Ltd
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#define LOG_TAG "mpu_resample"

#include "rc_mpu.h"
#include "rc_mpu_af.h"
#include "rc_comm_af.h"
#include "rc_log.h"
#include "rc_speex_resample.h"
#include "rc_format_convt.h"
#include "rc_channel_convt.h"

struct rc_mpu_resample_ctx {
    rc_bool rate_cvt;
    rc_bool fmt_cvt;
    rc_bool chn_cvt;

    struct rc_resample_ctx smp;
    struct rc_format_convt_ctx fmt;
    struct rc_channel_convt_ctx chn;
    struct rc_buffer_pool *in_pool;
};

static rc_s32 rc_mpu_resample_init_pool(struct rc_mpu_resample_ctx *ctx,
                                        rc_s32 buf_cnt, rc_s32 buf_size)
{
    struct rc_buffer_pool_cfg cfg;

    cfg.allocator = rc_allocator_get(RC_ALLOC_TYPE_MALLOC);
    cfg.type = RC_BUFFER_TYPE_AFRAME;
    cfg.initial_count = buf_cnt;
    cfg.max_count = buf_cnt;
    cfg.size = buf_size;

    ctx->in_pool = rc_buffer_pool_create(&cfg);
    if (!ctx->in_pool) {
        RC_LOGE("Create post-processing pool fail");
        return RC_ERR_NOMEM;
    }

    return RC_OK;
}

static struct rc_aframe *rc_mpu_resample_request_buffer(struct rc_buffer_pool *pool)
{
    rc_s32 ret = RC_OK;
    struct rc_aframe *frm = NULL;

    ret = rc_buffer_pool_request(pool, rc_pool_buf_wrapper(frm));
    if (ret != RC_OK)
        return NULL;

    return frm;
}

static rc_s32 rc_mpu_resample_deinit(struct rc_af_ctx *ctx)
{
    struct rc_mpu_resample_ctx *resample = ctx->mpu->priv_data;

    rc_buffer_pool_unref_safe(resample->in_pool);
    rc_resample_deinit(&resample->smp);
    rc_channel_convt_deinit(&resample->chn);
    rc_format_convt_deinit(&resample->fmt);
    return RC_OK;
}

static rc_s32 rc_mpu_resample_init(struct rc_af_ctx *ctx)
{
    rc_s32 ret = RC_OK;
    struct rc_mpu_resample_ctx *resample = ctx->mpu->priv_data;
    struct rc_audio_resample_attr *attr = &ctx->attr.smp;
    struct rc_audio_attr *input = &attr->input;
    struct rc_audio_attr *output = &attr->output;

    if (input->sample_rate != output->sample_rate) {
        ret = rc_resample_init(&resample->smp, attr);
        if (ret != RC_OK) {
            RC_LOGE("%s:%d", __FUNCTION__, __LINE__);
            goto __FAIL;
        }
        resample->rate_cvt = rc_true;
    }

    if (input->channels != output->channels) {
        ret = rc_channel_convt_init(&resample->chn, attr);
        resample->chn_cvt = rc_true;
    }

    /**
     * always create format convert event if the same format
     * for copying data from input to output buffer
     */
    ret = rc_format_convt_init(&resample->fmt, attr);
    resample->fmt_cvt = rc_true;

    ret = rc_mpu_resample_init_pool(resample, 2, 512*1024);
    if (ret != RC_OK) {
        RC_LOGE("%s:%d", __FUNCTION__, __LINE__);
        goto __FAIL;
    }

    return RC_OK;

__FAIL:
    rc_mpu_resample_deinit(ctx);
    return RC_ERR_AF_NULL_PTR;
}

static rc_s32 rc_mpu_resample_process(struct rc_af_ctx *ctx,
                                   struct rc_aframe *in_frm, struct rc_aframe *out_frm)
{
    rc_s32 ret = RC_OK;
    struct rc_mpu_resample_ctx *resample = ctx->mpu->priv_data;
    struct rc_aframe *input = in_frm;
    struct rc_aframe *temp1 = out_frm;
    struct rc_aframe *temp2 = NULL;
    struct rc_aframe *output = out_frm;

    temp1 = rc_mpu_resample_request_buffer(resample->in_pool);
    temp2 = rc_mpu_resample_request_buffer(resample->in_pool);
    if (temp1 == NULL || temp2 == NULL) {
        RC_LOGE("request buffer fail");
        ret = RC_ERR_AF_NOMEM;
        goto __EXIT;
    }

    if (resample->rate_cvt) {
        ret = rc_resample_process(&resample->smp, in_frm, temp1);
        if (ret != RC_OK) {
            RC_LOGE("resample rate fail, ret = %d", ret);
            goto __EXIT;
        }
        input = temp1;
    }

    if (resample->chn_cvt) {
        ret = rc_channel_convt_process(&resample->chn, input, temp2);
        if (ret != RC_OK) {
            RC_LOGE("channel_convt fail, ret = %d", ret);
            goto __EXIT;
        }
        input = temp2;
    }

    /**
     * always excute format convert event if the same format
     * for copying data from input to output buffer
     */
    ret = rc_format_convt_process(&resample->fmt, input, output);
    if (ret != RC_OK)
        RC_LOGE("format_convt fail, ret = %d", ret);

__EXIT:
    if (temp1)
        rc_aframe_unref(temp1);

    if (temp2)
        rc_aframe_unref(temp2);

    return ret;
}

struct rc_af_api resample_api = {
    .init    = rc_mpu_resample_init,
    .deinit  = rc_mpu_resample_deinit,
    .process = rc_mpu_resample_process,
};

struct rc_mpu_stub mpu_af_resample = {
    .name           = "resample",
    .type           = RC_MPU_TYPE_AF,
    .id             = RC_AF_TYPE_RESAMPLE,
    .priv_data_size = sizeof(struct rc_mpu_resample_ctx),
    .api            = &resample_api,
    .init_static    = NULL,
};
