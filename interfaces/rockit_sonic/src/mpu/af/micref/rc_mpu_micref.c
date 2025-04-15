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
#define LOG_TAG "mpu_micref"

#include <stdlib.h>
#include <string.h>

#include "rc_audio.h"
#include "rc_mpu.h"
#include "rc_mpu_af.h"
#include "rc_comm_af.h"
#include "rc_queue.h"
#include "rc_common.h"
#include "rc_log.h"
#include "rc_time.h"
#include "rc_samplefmt.h"
#include "rc_buffer_pool.h"

#define STREAM_MIC      0
#define STREAM_REF      1
#define MAX_STREAM_CNT  2

struct rc_mpu_micref_ctx {
    rc_s32 buf_size;
    struct rc_audio_micref_attr attr;
    struct rc_queue buf_queue[MAX_STREAM_CNT];
    rc_u32 queued_frames[MAX_STREAM_CNT];
};

static void rc_mpu_micref_release_frame(void *item)
{
    struct rc_aframe *frm = (struct rc_aframe *)item;

    if (frm != NULL)
        rc_aframe_unref(frm);
}

static rc_s32 micref_mix_data(
        struct rc_mpu_micref_ctx *ctx, struct rc_aframe *mic, struct rc_aframe *out)
{
    rc_s32 i = 0;
    rc_s32 j = 0;
    rc_u8 *base = (rc_u8 *)rc_aframe_get_data(mic);
    rc_s32 offset = rc_aframe_get_offset(mic);
    rc_s16 *mic_data = (rc_s16 *)(&base[offset]);
    rc_s32 mic_len = rc_aframe_get_length(mic);
    rc_s32 mic_byte_sample = rc_get_bytes_per_sample(rc_aframe_get_sample_fmt(mic));
    rc_s32 mic_chn = rc_aframe_get_channels(mic);
    rc_s32 mic_frm_size = mic_chn * mic_byte_sample;
    rc_s32 mic_frames = mic_len / mic_frm_size;
    rc_s16 *out_data = rc_aframe_get_data(out);
    rc_s32 target_frames = rc_min(mic_frames, ctx->attr.mix_frames);
    rc_s32 out_len = 0;
    rc_s32 mic_idx = 0;
    rc_s32 ref_idx = 0;
    rc_s32 used_bytes = 0;
    struct rc_aframe *ref = NULL;

__AGAIN:
    ref = rc_queue_head(&ctx->buf_queue[STREAM_REF]);
    if (ref == NULL) {
        out_len = target_frames * ctx->attr.output_chn * mic_byte_sample;

        memset(out_data, 0, out_len);
        for (i = 0; i < target_frames; i++) {
            mic_idx = 0;
            for (j = 0; j < ctx->attr.output_chn; j++) {
                if (ctx->attr.rec_layout & (1 << j)) {
                    out_data[i * ctx->attr.output_chn + j] = mic_data[i * mic_chn + mic_idx];
                    mic_idx++;
                }
            }
        }

        rc_aframe_clone_attr(out, mic);

        // update mic buf
        used_bytes = target_frames * mic_chn * mic_byte_sample;
        rc_aframe_set_offset(mic, offset + used_bytes);
        rc_aframe_set_length(mic, mic_len - used_bytes);

        rc_aframe_set_offset(out, 0);
        rc_aframe_set_length(out, out_len);
        rc_aframe_set_nb_frames(out, target_frames);
        rc_aframe_set_channels(out, ctx->attr.output_chn);
        rc_aframe_set_channel_layout(out, rc_audio_get_default_layout(ctx->attr.output_chn));

        goto __DONE;
    } else {
        rc_s16 *ref_data = NULL;
        rc_s32 ref_chn = rc_aframe_get_channels(ref);
        rc_s32 ref_frm_size = ref_chn * mic_byte_sample;
        rc_s32 ref_len = rc_aframe_get_length(ref);
        rc_s32 ref_frames = ref_len / ref_frm_size;
        rc_s32 process_frames = rc_min(target_frames, ref_frames);

        base = (rc_u8 *)rc_aframe_get_data(ref);
        offset = rc_aframe_get_offset(ref);
        ref_data = (rc_s16 *)&base[offset];

        for (i = 0; i < process_frames; i++) {
            mic_idx = 0;
            ref_idx = 0;
            for (j = 0; j < ctx->attr.output_chn; j++) {
                if (ctx->attr.rec_layout & (1 << j)) {
                    out_data[i * ctx->attr.output_chn + j] = mic_data[i * mic_chn + mic_idx];
                    mic_idx++;
                }
                if (ctx->attr.ref_layout & (1 << j)) {
                    out_data[i * ctx->attr.output_chn + j] = ref_data[i * ref_chn + ref_idx];
                    ref_idx++;
                }
            }
        }

        rc_aframe_clone_attr(out, mic);
        // update mic buf
        used_bytes = process_frames * mic_chn * mic_byte_sample;
        rc_aframe_set_offset(mic, rc_aframe_get_offset(mic) + used_bytes);
        rc_aframe_set_length(mic, mic_len - used_bytes);

        rc_aframe_set_offset(out, 0);
        rc_aframe_set_length(out, process_frames * ctx->attr.output_chn * mic_byte_sample);
        rc_aframe_set_nb_frames(out, process_frames);
        rc_aframe_set_channels(out, ctx->attr.output_chn);
        rc_aframe_set_channel_layout(out, rc_audio_get_default_layout(ctx->attr.output_chn));

        // update ref buf
        used_bytes = process_frames * ref_chn * mic_byte_sample;
        rc_aframe_set_offset(ref, rc_aframe_get_offset(ref) + used_bytes);
        rc_aframe_set_length(ref, ref_len - used_bytes);

        if (rc_aframe_get_length(ref) <= 0) {
            ref = rc_queue_pop(&ctx->buf_queue[STREAM_REF]);
            rc_aframe_unref(ref);
            ref = NULL;
        }

        // need more ref data, so retry to get more ref datas
        if (ref_frames < target_frames) {
            out_data += process_frames * ctx->attr.output_chn;
            mic_data += process_frames * mic_chn;

            target_frames -= process_frames;
            ALOGV("get again, targetFrames = %d", target_frames);
            goto __AGAIN;
        }
    }

__DONE:
    return RC_OK;
}

static rc_s32 rc_mpu_micref_init(struct rc_af_ctx *ctx)
{
    struct rc_mpu_micref_ctx *micref_ctx = ctx->mpu->priv_data;
    rc_s32 i = 0;

    for (i = 0; i < MAX_STREAM_CNT; i++) {
        rc_queue_init(&micref_ctx->buf_queue[i], 10);
        micref_ctx->queued_frames[i] = 0;
    }

    memcpy(&micref_ctx->attr, &ctx->attr.micref, sizeof(struct rc_audio_micref_attr));

    return RC_OK;
}

static rc_s32 rc_mpu_micref_deinit(struct rc_af_ctx *ctx)
{
    struct rc_mpu_micref_ctx *micref_ctx = ctx->mpu->priv_data;
    rc_s32 i = 0;

    for (i = 0; i < MAX_STREAM_CNT; i++) {
        rc_queue_flush(&micref_ctx->buf_queue[i], rc_mpu_micref_release_frame);
        rc_queue_deinit(&micref_ctx->buf_queue[i]);
        micref_ctx->queued_frames[i] = 0;
    }

    return RC_OK;
}

static rc_s32 rc_mpu_micref_send_frame(
        struct rc_af_ctx *ctx, rc_af_chn in_chn, struct rc_aframe *frm)
{
    rc_s32 ret = 0;
    rc_s32 sample_size = 0;
    rc_s32 channels = 0;
    struct rc_mpu_micref_ctx *micref_ctx = ctx->mpu->priv_data;
    struct rc_audio_micref_attr *attr = &ctx->attr.micref;
    rc_s32 frames = rc_aframe_get_nb_frames(frm);

    if (in_chn >= MAX_STREAM_CNT) {
        RC_LOGE("in_chn %d > %d is not support", in_chn, MAX_STREAM_CNT);
        return RC_ERR_AF_ILLEGAL_PARAM;
    }

    ret = rc_queue_push(&micref_ctx->buf_queue[in_chn], frm);
    if (ret != 0) {
        RC_LOGE("stream %d is full", in_chn);
        return RC_ERR_AF_NOMEM;
    }

    sample_size = rc_get_bytes_per_sample(rc_aframe_get_sample_fmt(frm));
    channels = rc_aframe_get_channels(frm);
    micref_ctx->buf_size = attr->mix_frames * sample_size * channels;

    micref_ctx->queued_frames[in_chn] += frames;

    return RC_OK;
}

static rc_s32 rc_mpu_micref_get_frame(
        struct rc_af_ctx *ctx, rc_af_chn out_chn, struct rc_aframe **frm)
{
    (void)out_chn;
    rc_s32 ret = 0;
    rc_s32 size = 0;
    struct rc_aframe *mic_frm = NULL;
    struct rc_aframe *out_frm = NULL;
    struct rc_mpu_micref_ctx *micref_ctx = ctx->mpu->priv_data;

    ret = rc_buffer_pool_request(ctx->pool, rc_pool_buf_wrapper(out_frm));
    if (ret != RC_OK || out_frm == NULL) {
        ret = RC_ERR_AF_NOMEM;
        goto __FAILED;
    }

    size = rc_aframe_get_size(out_frm);
    if (size < micref_ctx->buf_size) {
        ret = RC_ERR_AF_NOMEM;
        goto __FAILED;
    }

    memset(rc_aframe_get_data(out_frm), 0, size);
    // get mic data
    mic_frm = rc_queue_head(&micref_ctx->buf_queue[STREAM_MIC]);
    if (mic_frm == NULL) {
        RC_LOGV("no mic data, micref process failed.");
        ret = RC_ERR_AF_EMPTY;
        goto __FAILED;
    }

    ret = micref_mix_data(micref_ctx, mic_frm, out_frm);
    if (ret != RC_OK) {
        RC_LOGW("micref mix data failed. drop mic data.");
        ret = RC_ERR_AF_EMPTY;
        goto __FAILED;
    }

    if (rc_aframe_get_length(mic_frm) <= 0) {
        mic_frm = rc_queue_pop(&micref_ctx->buf_queue[STREAM_MIC]);
        rc_aframe_unref(mic_frm);
        mic_frm = NULL;
    }

    *frm = out_frm;

    return ret;
__FAILED:
    *frm = NULL;
    if (mic_frm != NULL) {
        mic_frm = rc_queue_pop(&micref_ctx->buf_queue[STREAM_MIC]);
        rc_aframe_unref(mic_frm);
    }
    rc_aframe_unref_safe(out_frm);

    return ret;
}

static rc_s32 rc_mpu_micref_control(struct rc_af_ctx *ctx, rc_s32 cmd, void *args)
{
    (void)ctx;
    (void)cmd;
    (void)args;

    return RC_OK;
}

struct rc_af_api micref_api = {
    .init       = rc_mpu_micref_init,
    .deinit     = rc_mpu_micref_deinit,
    .send_frame = rc_mpu_micref_send_frame,
    .get_frame  = rc_mpu_micref_get_frame,
    .control    = rc_mpu_micref_control,
};

struct rc_mpu_stub mpu_af_micref = {
    .name           = "micref",
    .type           = RC_MPU_TYPE_AF,
    .id             = RC_AF_TYPE_MICREF,
    .priv_data_size = sizeof(struct rc_mpu_micref_ctx),
    .api            = &micref_api,
    .init_static    = NULL,
};
