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
#define LOG_TAG "format_convt"

#include "rc_log.h"
#include "rc_errno.h"
#include "rc_comm_af.h"
#include "rc_samplefmt.h"
#include "rc_format_convt.h"
#include "audio_utils/format.h"
#include "system/audio-hal-enums.h"

static int rt_to_android_format(enum rc_audio_sample_fmt fmt)
{
    int android_fmt = AUDIO_FORMAT_PCM_16_BIT;

    switch (fmt) {
    case RC_AUDIO_SAMPLE_FMT_U8:
        android_fmt = AUDIO_FORMAT_PCM_8_BIT;
        break;
    case RC_AUDIO_SAMPLE_FMT_S16:
        android_fmt = AUDIO_FORMAT_PCM_16_BIT;
        break;
    case RC_AUDIO_SAMPLE_FMT_S32:
        android_fmt = AUDIO_FORMAT_PCM_32_BIT;
        break;
    case RC_AUDIO_SAMPLE_FMT_FLT:
        android_fmt = AUDIO_FORMAT_PCM_FLOAT;
        break;
    case RC_AUDIO_SAMPLE_FMT_S24:
        android_fmt = AUDIO_FORMAT_PCM_24_BIT_PACKED;
        break;
    default:
        RC_LOGE("fmt = %d not support", fmt);
        android_fmt = AUDIO_FORMAT_INVALID;
        break;
    }

    return android_fmt;
}

rc_s32 rc_format_convt_init(struct rc_format_convt_ctx *ctx,
                            struct rc_audio_resample_attr *attr)
{
    ctx->in_format = attr->input.fmt;
    ctx->out_format = attr->output.fmt;
    ctx->frame_size = attr->output.channels * rc_get_bytes_per_sample(ctx->out_format);
    ctx->file_out = NULL;

    return RC_OK;
}

rc_s32 rc_format_convt_deinit(struct rc_format_convt_ctx *ctx)
{
    (void)ctx;

    if (ctx->file_out != NULL) {
        fclose(ctx->file_out);
        ctx->file_out = NULL;
    }

    return RC_OK;
}

rc_s32 rc_format_convt_process(struct rc_format_convt_ctx *ctx,
                               struct rc_aframe *in_frm, struct rc_aframe *out_frm)
{
    rc_s32 frame = rc_aframe_get_nb_frames(in_frm);
    rc_s32 channels = rc_aframe_get_channels(in_frm);
    rc_s32 offset = rc_aframe_get_offset(in_frm);
    rc_s8 *in_data = (rc_s8 *)rc_aframe_get_data(in_frm)+offset;
    void  *out_data = rc_aframe_get_data(out_frm);
    rc_s32 in_fmt = rt_to_android_format(rc_aframe_get_sample_fmt(in_frm));
    rc_s32 out_fmt = rt_to_android_format(ctx->out_format);

    if (in_fmt == AUDIO_FORMAT_INVALID || out_fmt == AUDIO_FORMAT_INVALID) {
        rc_aframe_set_length(in_frm, 0);
        RC_LOGE("fmt is invalid, in = %d, out = %d", in_fmt, out_fmt);
        return RC_ERR_AF_ILLEGAL_PARAM;
    }

    memcpy_by_audio_format(out_data, out_fmt, (void *)in_data, in_fmt, frame * channels);
    rc_aframe_clone_attr(out_frm, in_frm);
    rc_aframe_set_length(out_frm, frame * ctx->frame_size);
    rc_aframe_set_sample_fmt(out_frm, ctx->out_format);
    rc_aframe_set_nb_frames(out_frm, frame);
    rc_aframe_set_length(in_frm, 0);

    if (ctx->file_out != NULL) {
        fwrite(out_data, 1, rc_aframe_get_length(out_frm), ctx->file_out);
        fflush(ctx->file_out);
    }

    return RC_OK;
}
