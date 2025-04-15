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
#define LOG_TAG "channel_convt"

#include "rc_log.h"
#include "rc_errno.h"
#include "rc_comm_af.h"
#include "rc_samplefmt.h"
#include "rc_channel_convt.h"
#include <audio_utils/channels.h>

rc_s32 rc_channel_convt_init(struct rc_channel_convt_ctx *ctx,
                             struct rc_audio_resample_attr *attr)
{
    ctx->in_channel = attr->input.channels;
    ctx->out_channel = attr->output.channels;

    ctx->file_out = NULL;//fopen("/data/test/chn_out.pcm", "wb");
    return RC_OK;
}

rc_s32 rc_channel_convt_deinit(struct rc_channel_convt_ctx *ctx)
{
    (void)ctx;

    if (ctx->file_out != NULL) {
        fclose(ctx->file_out);
        ctx->file_out = NULL;
    }

    return RC_OK;
}

rc_s32 rc_channel_convt_process(struct rc_channel_convt_ctx *ctx,
                                struct rc_aframe *in_frm, struct rc_aframe *out_frm)
{
    rc_s32 size  = 0;
    rc_s32 frame = rc_aframe_get_nb_frames(in_frm);
    rc_s32 offset = rc_aframe_get_offset(in_frm);
    rc_s32 length = rc_aframe_get_length(in_frm);
    rc_s8 *in_data = (rc_s8 *)rc_aframe_get_data(in_frm)+offset;
    rc_s8 *out_data = (rc_s8 *)rc_aframe_get_data(out_frm);
    enum rc_audio_sample_fmt fmt = rc_aframe_get_sample_fmt(in_frm);
    rc_s32 sample_size = rc_get_bytes_per_sample(fmt);

    size = adjust_channels((void *)in_data,  (size_t)ctx->in_channel,
                           (void *)out_data, (size_t)ctx->out_channel,
                           (rc_u32)sample_size, (size_t)length);

    rc_aframe_clone_attr(out_frm, in_frm);
    rc_aframe_set_length(out_frm, size);
    rc_aframe_set_channels(out_frm, ctx->out_channel);
    rc_aframe_set_nb_frames(out_frm, frame);
    rc_aframe_set_length(in_frm, 0);

    if (ctx->file_out != NULL) {
        fwrite(out_data, 1, rc_aframe_get_length(out_frm), ctx->file_out);
        fflush(ctx->file_out);
    }

    return RC_OK;
}
