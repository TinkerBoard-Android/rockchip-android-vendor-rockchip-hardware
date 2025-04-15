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
#define LOG_TAG "rkaudio_howling"

#include <unistd.h>
#include <fcntl.h>
#include <ctype.h>
#include <dlfcn.h>
#include <string.h>
#include <stdio.h>

#include "rc_rkaudio_howling.h"
#include "rc_log.h"
#include "rc_errno.h"
#include "rc_time.h"
#include "rc_samplefmt.h"

#define HOWLING_LIB_PATH    "librkaudio_effect_howling.so"
#define HOWLING_CONFIG_URI  "/vendor/etc/config_howling.json"

#define HOWLING_DEBUG_RECORD 0

#define LOAD_AND_CHECK(h, api, name)                                \
    do {                                                            \
        api = (typeof(api))dlsym(h, name);                          \
        if (!api) {                                                 \
            RC_LOGE("load api(%s) fail:(%s)!!!", name, dlerror());  \
            goto load_exit;                                         \
        }                                                           \
    } while (0)

static inline void howling_record_data(FILE *fp, char *file_name, void *data, rc_s32 size)
{
#if HOWLING_DEBUG_RECORD
    if (fp == NULL) {
        fp = fopen(file_name, "wb");
        if (fp == NULL) {
            RC_LOGE("Failed to open record file: %s err: %s", file_name, strerror(errno));
        }
    }
    if (fp != NULL) {
        fwrite(data, size, 1, fp);
        fflush(fp);
    }
#else
    (void)fp;
    (void)file_name;
    (void)data;
    (void)size;
#endif
}
static rc_s32 load_howling_lib(struct rc_rkaudio_howling_ctx *ctx)
{
    if (!ctx)
        return RC_ERR_ILLEGAL_PARAM;

    ctx->lib_handle = dlopen(HOWLING_LIB_PATH, RTLD_LAZY);
    if (ctx->lib_handle == NULL) {
        RC_LOGE("load %s fail, error %s", HOWLING_LIB_PATH, dlerror());
        return RC_ERR_NOT_PERM;
    }

    LOAD_AND_CHECK(ctx->lib_handle, ctx->func.init,   "rkaudio_howling_init");
    LOAD_AND_CHECK(ctx->lib_handle, ctx->func.destroy, "rkaudio_howling_destory");
    LOAD_AND_CHECK(ctx->lib_handle, ctx->func.process_short, "rkaudio_howling_short");
    LOAD_AND_CHECK(ctx->lib_handle, ctx->func.param_printf, "rkaudio_howling_param_printf");
    ALOGD("%s: load %s success", __FUNCTION__, HOWLING_LIB_PATH);

    return RC_OK;
load_exit:
    if (ctx->lib_handle)
        dlclose(ctx->lib_handle);

    ctx->lib_handle = NULL;
    return RC_ERR_NULL_PTR;
}

static rc_bool howling_need_swap_datas(struct rc_rkaudio_howling_ctx *ctx)
{
    rc_s32 channels     = ctx->attr.channels;
    rc_s32 ref_channels = ctx->channels[RC_HOWLING_AEC_REF];
    rc_s64 ref_layout   = ctx->layout[RC_HOWLING_AEC_REF];

    rc_s32 mic_channels = ctx->channels[RC_HOWLING_AEC_REC];
    rc_s64 mic_layout   = ctx->layout[RC_HOWLING_AEC_REC];
    rc_s64 layout       = 0;
    rc_s32 i            = 0;

    if (mic_channels + ref_channels != channels)
        return rc_true;

    /** mic1,mic2,...,ref1,ref2... */
    for (i = 0; i < mic_channels; i++)
        layout |= (1 << i);
    if (layout == mic_layout) {
        ctx->howling_params.ref_pos = REF_POSITION;
        return rc_false;
    }

    /** ref1,ref2...,mic1,mic2,... */
    for (i = 0; i < ref_channels; i++)
        layout |= (1 << i);
    if (layout == ref_layout) {
        ctx->howling_params.ref_pos = REC_POSITION;
        return rc_false;
    }

    return rc_true;
}

static rc_s32 howling_init_context(
        struct rc_rkaudio_howling_ctx *ctx, struct rc_audio_howling_attr *attr)
{
    rc_s32 i = 0;

    ctx->howling_params.uri = HOWLING_CONFIG_URI;
    ctx->howling_params.ref_pos = REF_POSITION;

    memcpy(&ctx->attr, attr, sizeof(struct rc_audio_howling_attr));

    if (attr->ref_channel_layout != 0) {
        ctx->layout[RC_HOWLING_AEC_REF] = attr->ref_channel_layout;
        for (i = 0; i < 32; i++) {
            if ((attr->ref_channel_layout & (1 << i)) != 0)
                ctx->channels[RC_HOWLING_AEC_REF] += 1;
        }
    }

    if (attr->rec_channel_layout != 0) {
        ctx->layout[RC_HOWLING_AEC_REC] = attr->rec_channel_layout;
        for (i = 0; i < 32; i++) {
            if ((attr->rec_channel_layout & (1 << i)) != 0)
                ctx->channels[RC_HOWLING_AEC_REC] += 1;
        }
    }

    if (attr->fmt != RC_AUDIO_SAMPLE_FMT_S16) {
        RC_LOGE("only support PCM_16, format = %d not support", attr->fmt);
        return RC_ERR_UNSUPPORT;
    }

    if (attr->frames == 0) {
        switch (attr->sample_rate) {
        case 8000:
            ctx->attr.frames = 16;
            break;
        case 16000:
            ctx->attr.frames = 32;
            break;
        case 24000:
            ctx->attr.frames = 48;
            break;
        case 32000:
            ctx->attr.frames = 64;
            break;
        case 44100:
            ctx->attr.frames = 88;
            break;
        case 48000:
            ctx->attr.frames = 96;
            break;
        default:
            RC_LOGE("samplerate=%d not support", attr->sample_rate);
            return RC_ERR_UNSUPPORT;
        }
    }

    /**
     * only support this datas:
     * rec1,rec2,...,ref1,ref2...
     * this means ref datas must after the mic datas
     */
    ctx->need_swap = howling_need_swap_datas(ctx);
    ctx->rec_process_mode = RC_HOWLING_REC_PROCESS_NORMAL;

    if (attr->pass_through_rec_ref) {
        ctx->output_channels = ctx->channels[RC_HOWLING_AEC_REC]
                                + ctx->channels[RC_HOWLING_AEC_REF];
        ctx->output_channel_layout = (2 << (ctx->output_channels - 1)) - 1;
        ctx->howling_params.ref_pos = REF_POSITION;
        ctx->need_swap = rc_true;
        ctx->attr.bypass = rc_false;
        return RC_OK;
    }

    RC_LOGD("audio howling init info:");
    RC_LOGD("src parameter : (%d Hz, %d ch, format: %d)",
            ctx->attr.sample_rate, ctx->attr.channels, ctx->attr.fmt);
    RC_LOGD("ref layout : 0x%llx, channel=%d",
            ctx->layout[RC_HOWLING_AEC_REF], ctx->channels[RC_HOWLING_AEC_REF]);
    RC_LOGD("rec layout : 0x%llx, channel=%d",
            ctx->layout[RC_HOWLING_AEC_REC], ctx->channels[RC_HOWLING_AEC_REC]);
    RC_LOGD("swap=%d, ref_pos=0x%f, frames=%d",
            ctx->need_swap, ctx->howling_params.ref_pos, ctx->attr.frames);

    ctx->rkaudio_ctx = ctx->func.init(ctx->attr.sample_rate,
                                      rc_get_bytes_per_sample(ctx->attr.fmt) * 8,
                                      ctx->channels[RC_HOWLING_AEC_REC],
                                      ctx->channels[RC_HOWLING_AEC_REF],
                                      &ctx->howling_params);
    if (ctx->rkaudio_ctx == NULL) {
        RC_LOGE("rkaudio howling init failed.");
        return RC_ERR_NULL_PTR;
    }

    ctx->output_channels = ctx->channels[RC_HOWLING_AEC_REC];
    ctx->output_channel_layout = (2 << (ctx->output_channels - 1)) - 1;
    RC_LOGD("out channel=%d, layout=0x%x", ctx->output_channels, ctx->output_channel_layout);

    return RC_OK;
}

static rc_s32 howling_process_short(
        struct rc_rkaudio_howling_ctx *ctx,
        struct rc_aframe *in_frm,
        struct rc_aframe *out_frm)
{
    rc_u8 *data   = NULL;
    rc_s16 *in    = NULL;
    rc_s16 *out   = NULL;
    rc_u32 offset = 0;
    rc_s32 length = 0;
    rc_s32 size = 0;

    data = (rc_u8 *)rc_aframe_get_data(in_frm);
    offset = rc_aframe_get_offset(in_frm);
    in = (rc_s16 *)(&data[offset]);
    length = ctx->attr.frames * (ctx->channels[RC_HOWLING_AEC_REC]
                                    + ctx->channels[RC_HOWLING_AEC_REF]);
    out = (rc_s16 *)rc_aframe_get_data(out_frm);

    howling_record_data(ctx->record_in_fp, "/data/howling_in.pcm", data, length * 2);

    size = ctx->func.process_short(ctx->rkaudio_ctx, in, out, length);

    rc_aframe_clone_attr(out_frm, in_frm);
    rc_aframe_set_offset(out_frm, 0);
    rc_aframe_set_length(out_frm, size);
    rc_aframe_set_channels(out_frm, ctx->output_channels);
    rc_aframe_set_channel_layout(out_frm, ctx->output_channel_layout);

    howling_record_data(ctx->record_out_fp, "/data/howling_out.pcm", out, size);

    return size;
}

rc_s32 rc_rkaudio_howling_init(
        struct rc_rkaudio_howling_ctx *ctx,
        struct rc_audio_howling_attr *attr)
{
    rc_s32 ret = 0;

    ret = load_howling_lib(ctx);
    if (ret != RC_OK)
        return ret;

    ret = howling_init_context(ctx, attr);
    if (ret != RC_OK)
        return ret;

    return RC_OK;
}

rc_s32 rc_rkaudio_howling_deinit(struct rc_rkaudio_howling_ctx *ctx)
{
    if (ctx->rkaudio_ctx) {
        ctx->func.destroy(ctx->rkaudio_ctx);
        ctx->rkaudio_ctx = NULL;
    }

    if (ctx->lib_handle != NULL) {
        dlclose(ctx->lib_handle);
        ctx->lib_handle = NULL;
    }
    if (ctx->record_in_fp) {
        fclose(ctx->record_in_fp);
        ctx->record_in_fp = NULL;
    }
    if (ctx->record_out_fp) {
        fclose(ctx->record_out_fp);
        ctx->record_out_fp = NULL;
    }

    return 0;
}

rc_s32 rc_rkaudio_howling_process(
        struct rc_rkaudio_howling_ctx *ctx,
        struct rc_aframe *in_frm,
        struct rc_aframe *out_frm)
{
    rc_s32 out_size = 0;

    if (ctx->attr.channels < 2) {
        RC_LOGE("process channels %d is less than 2", ctx->attr.channels);
        return RC_ERR_UNSUPPORT;
    }

    out_size = howling_process_short(ctx, in_frm, out_frm);

    rc_aframe_unref_safe(in_frm);

    return RC_OK;
}
