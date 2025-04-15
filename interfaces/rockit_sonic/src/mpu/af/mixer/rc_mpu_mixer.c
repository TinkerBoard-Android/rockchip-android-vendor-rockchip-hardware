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
#define LOG_TAG "mixer"

#include <stdlib.h>
#include <string.h>

#include "rc_time.h"
#include "rc_log.h"
#include "rc_mpu.h"
#include "rc_common.h"
#include "rc_mpu_af.h"
#include "rc_comm_af.h"
#include "rc_queue.h"
#include "rc_samplefmt.h"

#define MAX_STREAM_CNT  5
#define MIX_VOLUME      0.717

#define MIXER_RECORD_DATA   0

struct rc_mpu_mixer_ctx {
    rc_s32 mix_frames;
    rc_s32 buf_size;
    struct rc_queue stream[MAX_STREAM_CNT];
    rc_u32 stream_frames[MAX_STREAM_CNT];

    FILE *record_in_fp[MAX_STREAM_CNT];
    FILE *record_out_fp;
};

static inline void mixer_record_data(FILE *fp, char *file_name, void *data, rc_s32 size)
{
#if MIXER_RECORD_DATA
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

static void rc_mpu_mixer_release_frame(void *item)
{
    struct rc_aframe *frm = (struct rc_aframe *)item;

    if (frm != NULL)
        rc_aframe_unref(frm);
}

static rc_s32 rc_mpu_mixer_init(struct rc_af_ctx *ctx)
{
    rc_s32 i = 0;
    rc_s32 sample_size = 0;
    struct rc_mpu_mixer_ctx *mixer = ctx->mpu->priv_data;
    struct rc_audio_mixer_attr *attr = &ctx->attr.mix;

    if (attr->stream_count > MAX_STREAM_CNT) {
        RC_LOGE("count %d > %d is not support", attr->stream_count, MAX_STREAM_CNT);
        return RC_ERR_ILLEGAL_PARAM;
    }

    for (i = 0; i < MAX_STREAM_CNT; i++) {
        rc_queue_init(&mixer->stream[i], 10);
        mixer->stream_frames[i] = 0;
    }

    sample_size = rc_get_bytes_per_sample(attr->input.fmt);
    mixer->mix_frames = attr->frames;
    mixer->buf_size = mixer->mix_frames * sample_size * attr->input.channels;
    RC_LOGD("mixer: rate=%d, channels=%d, fmt=%d, frame=%d, buf_size=%d",
        attr->input.sample_rate, attr->input.channels,
        attr->input.fmt, attr->frames, mixer->buf_size);

    return RC_OK;
}

static rc_s32 rc_mpu_mixer_deinit(struct rc_af_ctx *ctx)
{
    rc_s32 i = 0;
    struct rc_mpu_mixer_ctx *mixer = ctx->mpu->priv_data;

    if (mixer->record_out_fp != NULL)
        fclose(mixer->record_out_fp);

    for (i = 0; i < MAX_STREAM_CNT; i++) {
        if (mixer->record_in_fp[i] != NULL)
            fclose(mixer->record_in_fp[i]);
        rc_queue_flush(&mixer->stream[i], rc_mpu_mixer_release_frame);
        rc_queue_deinit(&mixer->stream[i]);
        mixer->stream_frames[i] = 0;
    }

    return RC_OK;
}

static rc_s32 rc_mpu_mixer_send_frame(
        struct rc_af_ctx *ctx, rc_af_chn in_chn, struct rc_aframe *frm)
{
    rc_s32 ret = 0;
    struct rc_mpu_mixer_ctx *mixer = ctx->mpu->priv_data;
    struct rc_audio_mixer_attr *attr = &ctx->attr.mix;
    rc_s32 channel = rc_aframe_get_channels(frm);
    rc_s32 rate = rc_aframe_get_sample_rate(frm);
    rc_s32 frames = rc_aframe_get_nb_frames(frm);
    enum rc_audio_sample_fmt fmt = rc_aframe_get_sample_fmt(frm);

    if (in_chn >= MAX_STREAM_CNT) {
        RC_LOGE("in_chn %d > %d is not support", in_chn, MAX_STREAM_CNT);
        return RC_ERR_AF_ILLEGAL_PARAM;
    }

    if (channel != attr->input.channels ||
        rate != attr->input.sample_rate ||
        fmt != attr->input.fmt) {
        RC_LOGE("input(%d, %d, %d) is unsupport", rate, channel, fmt);
        return RC_ERR_AF_ILLEGAL_PARAM;
    }

    ret = rc_queue_push(&mixer->stream[in_chn], frm);
    if (ret != 0) {
        RC_LOGE("stream %d is full", in_chn);
        return RC_ERR_AF_NOMEM;
    }

    {
        char file_name[256];

        snprintf(file_name, sizeof(file_name), "/data/mixer_in_%d.pcm", in_chn);
        mixer_record_data(mixer->record_in_fp[in_chn],
                          file_name,
                          rc_aframe_get_data(frm),
                          rc_aframe_get_length(frm));
    }

    mixer->stream_frames[in_chn] += frames;
    return RC_OK;
}

static rc_s32 rc_mpu_mixer_16bit(
        rc_s16 *in_data, rc_s16 *out_data, rc_s32 frame, rc_s32 channels)
{
    rc_s32 i = 0;
    rc_s32 chn = 0;
    rc_float temp = 0.0;

    for (i = 0; i < frame; i++) {
        for (chn = 0; chn < channels; chn++) {
            temp = (rc_float)(*out_data) + (rc_float)(*in_data) * MIX_VOLUME;
            *out_data = (rc_s16)temp;

            out_data++;
            in_data++;
        }
    }

    return 0;
}

static rc_s32 rc_mpu_mixer_frame(
        struct rc_mpu_mixer_ctx *mixer, struct rc_aframe *in_frm,
        struct rc_aframe *out_frm, rc_s32 out_frame)
{
    rc_s32 in_length = rc_aframe_get_length(in_frm);
    rc_s32 in_offset = rc_aframe_get_offset(in_frm);
    rc_s8 *in_data   = (rc_s8 *)rc_aframe_get_data(in_frm) + in_offset;
    rc_s32 in_nb_frame = rc_aframe_get_nb_frames(in_frm);
    rc_s32 channels   = rc_aframe_get_channels(in_frm);
    enum rc_audio_sample_fmt fmt = rc_aframe_get_sample_fmt(in_frm);
    rc_s32 sample_size = rc_get_bytes_per_sample(fmt);
    rc_s32 out_offset = out_frame * sample_size * channels;
    rc_s8 *out_data   = (rc_s8 *)rc_aframe_get_data(out_frm) + out_offset;
    rc_s32 mix_frame = mixer->mix_frames - out_frame;
    rc_s32 size = 0;

    mix_frame = rc_min(in_nb_frame, mix_frame);
    size = mix_frame * sample_size * channels;
    switch (fmt) {
    case RC_AUDIO_SAMPLE_FMT_S16:
        rc_mpu_mixer_16bit((rc_s16 *)in_data, (rc_s16 *)out_data, mix_frame, channels);
        break;
    default:
        RC_LOGD("add more mixer here, fmt = %d", fmt);
        break;
    }

    rc_aframe_set_nb_frames(in_frm, in_nb_frame - mix_frame);
    rc_aframe_set_offset(in_frm, in_offset + size);
    rc_aframe_set_length(in_frm, in_length - size);
    return mix_frame;
}

static rc_s32 rc_mpu_mixer_get_frame(
        struct rc_af_ctx *ctx, rc_af_chn out_chn, struct rc_aframe **frm)
{
    (void)out_chn;
    rc_s32 i = 0;
    rc_s32 ret = 0;
    rc_s32 cur_frames = 0;
    rc_s32 frames = 0;
    rc_s32 size = 0;
    rc_s32 got_frames = 0;
    rc_u64 pts = 0;
    struct rc_aframe *in_frm = NULL;
    struct rc_aframe *out_frm = NULL;
    struct rc_mpu_mixer_ctx *mixer = ctx->mpu->priv_data;
    struct rc_audio_mixer_attr *attr = &ctx->attr.mix;

    ret = rc_buffer_pool_request(ctx->pool, rc_pool_buf_wrapper(out_frm));
    if (ret != RC_OK) {
        *frm = NULL;
        return RC_ERR_AF_NOMEM;
    }

    size = rc_aframe_get_size(out_frm);
    if (size < mixer->buf_size) {
        RC_LOGE("size = %d is too small, need size = %d", size, mixer->buf_size);
        *frm = NULL;
        rc_aframe_unref(out_frm);
        return RC_ERR_AF_NOMEM;
    }

    memset(rc_aframe_get_data(out_frm), 0, size);
    for (i = 0; i < MAX_STREAM_CNT; i++) {
        if (mixer->stream_frames[i] < mixer->mix_frames)
            continue;

        cur_frames = 0;
        got_frames = 1;
        do {
            in_frm = rc_queue_head(&mixer->stream[i]);
            frames = rc_mpu_mixer_frame(mixer, in_frm, out_frm, cur_frames);
            if (frames == 0) {
                RC_LOGE("mix frames is 0, break it.");
                break;
            }
            cur_frames += frames;
            mixer->stream_frames[i] -= frames;
            pts = rc_aframe_get_pts(in_frm);
            if (rc_aframe_get_length(in_frm) == 0) {
                in_frm = rc_queue_pop(&mixer->stream[i]);
                rc_aframe_unref(in_frm);
                in_frm = NULL;
            }
        } while (cur_frames < mixer->mix_frames);
    }

    if (!got_frames) {
        rc_aframe_unref(out_frm);
        *frm = NULL;
    } else {
        *frm = out_frm;
        rc_aframe_set_nb_frames(out_frm, mixer->mix_frames);
        rc_aframe_set_offset(out_frm, 0);
        rc_aframe_set_length(out_frm, mixer->buf_size);
        rc_aframe_set_sample_fmt(out_frm, attr->input.fmt);
        rc_aframe_set_channels(out_frm, attr->input.channels);
        rc_aframe_set_sample_rate(out_frm, attr->input.sample_rate);
        rc_aframe_set_pts(out_frm, pts);
        rc_aframe_set_nb_frames(out_frm, mixer->mix_frames);

        mixer_record_data(mixer->record_out_fp,
                          "/data/mixer_out.pcm",
                          rc_aframe_get_data(out_frm),
                          rc_aframe_get_length(out_frm));
    }

    return got_frames ? RC_OK : RC_ERR_AF_NOMEM;
}

struct rc_af_api mixer_api = {
    .init       = rc_mpu_mixer_init,
    .deinit     = rc_mpu_mixer_deinit,
    .send_frame = rc_mpu_mixer_send_frame,
    .get_frame  = rc_mpu_mixer_get_frame,
};

struct rc_mpu_stub mpu_af_mixer = {
    .name           = "audio_mixer",
    .type           = RC_MPU_TYPE_AF,
    .id             = RC_AF_TYPE_MIXER,
    .priv_data_size = sizeof(struct rc_mpu_mixer_ctx),
    .api            = &mixer_api,
    .init_static    = NULL,
};
