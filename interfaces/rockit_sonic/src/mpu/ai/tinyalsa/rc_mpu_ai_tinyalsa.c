// SPDX-License-Identifier: GPL-2.0
/*
 * hal ai node implementation
 *
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd
 */
#define LOG_TAG "ai_tinyalsa"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rc_log.h"
#include "rc_errno.h"
#include "rc_time.h"
#include "rc_mpu_ai.h"
#include "rc_audio_frame.h"
#include "tinyalsa/asoundlib.h"
#include "rc_samplefmt.h"
#include <utils/Log.h>

#define RECORD_AI_DATA   0

struct rc_ai_tinyalsa_ctx {
    struct pcm *pcm;
    struct pcm_config cfg;
    rc_s32 standby;
    rc_s32 card;
    rc_s32 device;
    enum rc_audio_sample_fmt fmt;

    FILE *record_fp;
};

static rc_s32 rc_mpu_ai_tinymix_config(struct rc_ai_ctx *ctx)
{
    (void)ctx;
    /** add codes here */
    return RC_OK;
}

static rc_s32 rc_ai_tinyalsa_deinit(struct rc_ai_ctx *ctx)
{
    struct rc_ai_tinyalsa_ctx *tinyalsa =
             (struct rc_ai_tinyalsa_ctx *)ctx->mpu->priv_data;

    if (tinyalsa->pcm != NULL) {
        pcm_close(tinyalsa->pcm);
        RC_LOGD("close pcm");
    }

    tinyalsa->pcm = NULL;
    tinyalsa->standby = 1;
    return RC_OK;
}

static rc_s32 rc_mpu_ai_open_card(struct rc_ai_ctx *ctx)
{
    struct rc_ai_tinyalsa_ctx *tinyalsa =
                     (struct rc_ai_tinyalsa_ctx *)ctx->mpu->priv_data;
    struct pcm_config *cfg = &tinyalsa->cfg;
    rc_s32 card = tinyalsa->card;
    rc_s32 device = tinyalsa->device;

    RC_LOGD("rate = %d, channels = %d, format = %d", cfg->rate, cfg->channels, cfg->format);
    RC_LOGD("period_size = %d, period_count = %d", cfg->period_size, cfg->period_count);
    RC_LOGD("start_threshold = %d, stop_threshold = %d",
        cfg->start_threshold, cfg->stop_threshold);
    RC_LOGD("silence_threshold = %d, silence_size = %d, avail_min = %d",
        cfg->silence_threshold, cfg->silence_size, cfg->avail_min);

    rc_mpu_ai_tinymix_config(ctx);
    tinyalsa->pcm = pcm_open(card, device, PCM_IN | PCM_MONOTONIC, cfg);
    if (!tinyalsa->pcm || !pcm_is_ready(tinyalsa->pcm)) {
        RC_LOGE("pcm_open(%d, %d) fail, %s", card, device, pcm_get_error(tinyalsa->pcm));
        rc_ai_tinyalsa_deinit(ctx);
        return RC_ERR_ILLEGAL_PARAM;
    }

    tinyalsa->standby = 0;
    RC_LOGD("pcm_open(%d, %d) %p success", card, device, tinyalsa->pcm);
    return RC_OK;
}

static rc_s32 rc_ai_tinyalsa_init(struct rc_ai_ctx *ctx)
{
    struct rc_aio_sound_attr *attr = &ctx->attr.sound;
    struct rc_ai_tinyalsa_ctx *tinyalsa =
                     (struct rc_ai_tinyalsa_ctx *)ctx->mpu->priv_data;
    struct pcm_config *cfg = &tinyalsa->cfg;

    tinyalsa->card = attr->card;
    tinyalsa->device = attr->device;
    tinyalsa->fmt = attr->format;
    tinyalsa->standby = 1;

    memset(cfg, 0, sizeof(struct pcm_config));
    cfg->channels = attr->channels;
    cfg->rate = attr->sample_rate;
    cfg->period_size = attr->period_size;
    cfg->period_count = attr->period_count;
    cfg->format = rc_samples_fmt_to_alsa(attr->format);
    cfg->start_threshold = attr->start_threshold;
    cfg->stop_threshold = attr->stop_threshold;
    cfg->silence_threshold = attr->silence_threshold;
    cfg->silence_size = attr->silence_size;
    cfg->avail_min = attr->avail_min;

    rc_mpu_ai_open_card(ctx);
    return RC_OK;
}

static rc_s32 rc_ai_tinyalsa_get_frame(struct rc_ai_ctx *ctx,
                                  struct rc_aframe *frm)
{
    rc_s32 ret = 0;
    rc_s32 size = 0;
    rc_u64 pts = 0;
    struct rc_ai_tinyalsa_ctx *tinyalsa =
                     (struct rc_ai_tinyalsa_ctx *)ctx->mpu->priv_data;
    struct pcm *pcm = NULL;
    struct pcm_config *cfg = &tinyalsa->cfg;
    rc_s16 *data = (rc_s16 *)rc_aframe_get_data(frm);

    if (tinyalsa->standby) {
        ret = rc_mpu_ai_open_card(ctx);
        if (ret != RC_OK) {
            rc_time_msleep(10);
            return ret;
        }
    }

    pcm = tinyalsa->pcm;
    if (pcm == NULL)
        return RC_ERR_NULL_PTR;

    size = pcm_frames_to_bytes(pcm, cfg->period_size);
    ret = pcm_read(pcm, (void *)data, size);
    if (ret != 0) {
        RC_LOGE("pcm_read error, ret = %d, %s, size = %d, %d",
            ret, pcm_get_error(pcm), size, cfg->period_size);
        rc_ai_tinyalsa_deinit(ctx);
        rc_time_msleep(10);
        return RC_ERR_AI_ILLEGAL_PARAM;
    }

    pts = rc_time_get_relative_us();
    rc_aframe_set_offset(frm, 0);
    rc_aframe_set_length(frm, size);
    rc_aframe_set_channels(frm, cfg->channels);
    rc_aframe_set_sample_rate(frm, cfg->rate);
    rc_aframe_set_pts(frm, pts);
    rc_aframe_set_nb_frames(frm, cfg->period_size);
    rc_aframe_set_sample_fmt(frm, tinyalsa->fmt);

#if RECORD_AI_DATA
    if (tinyalsa->record_fp == NULL) {
        char file_name[128];

        snprintf(file_name, sizeof(file_name), "/data/ai_data.pcm");
        tinyalsa->record_fp = fopen(file_name, "wb");
    }
    if (tinyalsa->record_fp != NULL) {
        fwrite((rc_u8 *)data, 1, size, tinyalsa->record_fp);
        fflush(tinyalsa->record_fp);
    }
#endif

    return RC_OK;
}

struct rc_ai_api ai_tinyalsa_api = {
    .init           = rc_ai_tinyalsa_init,
    .deinit         = rc_ai_tinyalsa_deinit,
    .get_frame      = rc_ai_tinyalsa_get_frame,
};

struct rc_mpu_stub mpu_ai_tinyalsa = {
    .name           = "tinyalsa_ai",
    .type           = RC_MPU_TYPE_AI,
    .id             = RC_AI_ID_TINYALSA,
    .priv_data_size = sizeof(struct rc_ai_tinyalsa_ctx),
    .api            = &ai_tinyalsa_api,
    .init_static    = NULL,
};
