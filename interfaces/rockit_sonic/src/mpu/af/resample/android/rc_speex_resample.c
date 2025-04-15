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
#define LOG_TAG "speex_resample"

#include "rc_speex_resample.h"
#include "rc_comm_af.h"
#include "rc_errno.h"
#include "rc_log.h"

rc_s32 rc_resample_init(struct rc_resample_ctx *ctx, struct rc_audio_resample_attr *attr)
{
    rc_s32 ret = 0;
    rc_s32 in_rate = attr->input.sample_rate;
    rc_s32 out_rate = attr->output.sample_rate;
    rc_s32 channels = attr->input.channels;

    struct resampler_itfe *resampler = NULL;

    ret = create_resampler(in_rate,
                           out_rate,
                           channels,
                           RESAMPLER_QUALITY_DEFAULT,
                           NULL,
                           &resampler);
    if (ret != 0) {
        RC_LOGE("failure to create resampler ret = %d", ret);
        return RC_ERR_AF_ILLEGAL_PARAM;
    }

    ctx->resampler = resampler;
    ctx->in_rate = in_rate;
    ctx->out_rate = out_rate;
    return RC_OK;
}

rc_s32 rc_resample_deinit(struct rc_resample_ctx *ctx)
{
    if (ctx->resampler != NULL) {
        release_resampler(ctx->resampler);
        ctx->resampler = NULL;
    }

    return RC_OK;
}

rc_s32 rc_resample_process(struct rc_resample_ctx *ctx,
                           struct rc_aframe *in_frm, struct rc_aframe *out_frm)
{
    rc_s32 ret = RC_OK;
    rc_s32 out_frame = 0;
    rc_s32 in_frame = rc_aframe_get_nb_frames(in_frm);
    rc_s32 offset = rc_aframe_get_offset(in_frm);
    rc_s32 channels = rc_aframe_get_channels(in_frm);
    rc_s8  *data = (rc_s8 *)rc_aframe_get_data(in_frm)+offset;
    rc_s16 *in_data = (rc_s16 *)&data[offset];
    rc_s16 *out_data = (rc_s16 *)rc_aframe_get_data(out_frm);
    rc_s32 sample_size = 2;

    if (ctx->resampler == NULL)
        return -1;

    ret = ctx->resampler->resample_from_input(ctx->resampler,
                                              in_data, (size_t *)&in_frame,
                                              out_data, (size_t *)&out_frame);
    if (ret != 0) {
        out_frame = 0;
        ret = RC_ERR_AF_ILLEGAL_PARAM;
    }

    rc_aframe_clone_attr(out_frm, in_frm);
    rc_aframe_set_length(out_frm, out_frame * sample_size * channels);
    rc_aframe_set_sample_rate(out_frm, ctx->out_rate);
    rc_aframe_set_nb_frames(out_frm, out_frame);
    rc_aframe_set_length(in_frm, 0);

    return ret;
}
