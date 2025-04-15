// SPDX-License-Identifier: GPL-2.0
/*
 * hal ai node implementation
 *
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd
 */
#define LOG_TAG "ao_tinyalsa"

#include <string.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "rc_log.h"
#include "rc_errno.h"
#include "rc_time.h"
#include "rc_mpu_ao.h"
#include "rc_audio_frame.h"
#include "tinyalsa/asoundlib.h"
#include "rc_samplefmt.h"

#define AO_RECORD_DATA   0

struct rc_ao_tinyalsa_ctx {
    struct pcm *pcm;
    struct pcm_config cfg;

    rc_s32 card;
    rc_s32 device;
    enum rc_audio_sample_fmt fmt;

    FILE *record_fp;
};

static rc_s32 rc_mpu_ao_tinyalsa_deinit(struct rc_ao_ctx *ctx)
{
    struct rc_ao_tinyalsa_ctx *tinyalsa =
             (struct rc_ao_tinyalsa_ctx *)ctx->mpu->priv_data;

    if (tinyalsa->record_fp != NULL)
        fclose(tinyalsa->record_fp);

    if (tinyalsa->pcm != NULL)
        pcm_close(tinyalsa->pcm);

    tinyalsa->pcm = NULL;
    return RC_OK;
}

static rc_s32 rc_mpu_ao_tinymix_config(struct rc_ao_ctx *ctx)
{
    (void)ctx;
    /** add codes here */
    return RC_OK;
}

static rc_s32 rc_mpu_ao_tinyalsa_init(struct rc_ao_ctx *ctx)
{
    rc_s32 card;
    rc_s32 device;
    struct rc_aio_sound_attr *attr = &ctx->attr.sound;
    struct rc_ao_tinyalsa_ctx *tinyalsa =
                     (struct rc_ao_tinyalsa_ctx *)ctx->mpu->priv_data;
    struct pcm_config *cfg = &tinyalsa->cfg;

    card = attr->card;
    device = attr->device;
    tinyalsa->card = card;
    tinyalsa->device = device;
    tinyalsa->fmt = attr->format;

    memset(cfg, 0, sizeof(struct pcm_config));

    cfg->channels = attr->channels;
    cfg->rate = attr->sample_rate;
    cfg->period_size = attr->period_size;
    cfg->period_count = attr->period_count;
    cfg->format = rc_samples_fmt_to_alsa(attr->format);
    cfg->start_threshold = attr->start_threshold;
    cfg->stop_threshold = attr->stop_threshold;
    cfg->silence_threshold = attr->silence_threshold;

    RC_LOGD("rate = %d, channel = %d, format = %d", cfg->rate, cfg->channels, cfg->format);
    RC_LOGD("period_size = %d, period_count = %d", cfg->period_size, cfg->period_count);
    RC_LOGD("start_threshold = %d, stop_threshold = %d, silence_threshold = %d",
        cfg->start_threshold, cfg->stop_threshold, cfg->silence_threshold);
    RC_LOGD("silence_threshold = %d, silence_size = %d, avail_min = %d",
        cfg->silence_threshold, cfg->silence_size, cfg->avail_min);

    rc_mpu_ao_tinymix_config(ctx);
    tinyalsa->pcm = pcm_open(card, device, PCM_OUT | PCM_MONOTONIC, cfg);
    if (!tinyalsa->pcm || !pcm_is_ready(tinyalsa->pcm)) {
        RC_LOGE("pcm_open(%d, %d) fail, %s", card, device, pcm_get_error(tinyalsa->pcm));
        rc_mpu_ao_tinyalsa_deinit(ctx);
        return RC_ERR_ILLEGAL_PARAM;
    }
    RC_LOGD("pcm_open(%d, %d) success", card, device);
    return RC_OK;
}

static rc_s32 rc_mpu_ao_tinyalsa_send_frame(struct rc_ao_ctx *ctx, struct rc_aframe *frm)
{
    rc_s32 ret    = 0;
    rc_s32 length = rc_aframe_get_length(frm);
    rc_s8 *data   = (rc_s8 *)rc_aframe_get_data(frm);

    struct rc_ao_tinyalsa_ctx *tinyalsa =
                     (struct rc_ao_tinyalsa_ctx *)ctx->mpu->priv_data;
    struct pcm *pcm = tinyalsa->pcm;

    if (pcm == NULL)
        return RC_ERR_NULL_PTR;

    ret = pcm_write(pcm, data, length);
    if (ret != 0)
        RC_LOGE("pcm_write error, ret = %d, %s", ret, pcm_get_error(pcm));

#if AO_RECORD_DATA
    if (tinyalsa->record_fp == NULL) {
        char file_name[256];

        snprintf(file_name, sizeof(file_name), "/data/ao_%d_%d.pcm",
                    tinyalsa->card, tinyalsa->device);
        tinyalsa->record_fp = fopen(file_name, "wb");
        if (tinyalsa->record_fp == NULL)
            RC_LOGE("fopen %s fail, %s", file_name, strerror(errno));
    }
    if (tinyalsa->record_fp != NULL) {
        fwrite(data, 1, length, tinyalsa->record_fp);
        fflush(tinyalsa->record_fp);
    }
#endif

    RC_LOGV("%s: data %p length %d", __FUNCTION__, data, length);

    return RC_OK;
}

struct rc_ao_api ao_tinyalsa_api = {
    .init           = rc_mpu_ao_tinyalsa_init,
    .deinit         = rc_mpu_ao_tinyalsa_deinit,
    .send_frame     = rc_mpu_ao_tinyalsa_send_frame,
};

struct rc_mpu_stub mpu_ao_tinyalsa = {
    .name           = "tinyalsa_ao",
    .type           = RC_MPU_TYPE_AO,
    .id             = RC_AO_ID_TINYALSA,
    .priv_data_size = sizeof(struct rc_ao_tinyalsa_ctx),
    .api            = &ao_tinyalsa_api,
    .init_static    = NULL,
};
