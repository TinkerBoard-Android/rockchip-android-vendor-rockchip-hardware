/*
 * Copyright 2025 Rockchip Electronics Co. LTD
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
 *
 */

#define LOG_TAG "rc_eq_drc"

#include <dlfcn.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rc_rkaudio_eqdrc.h"
#include "rc_eqdrc_param_event.h"
#include "rc_samplefmt.h"
#include "rc_log.h"
#include "rc_malloc.h"
#include "rc_errno.h"

#define EQ_DRC_CONFIG_FILE      "/vendor/etc/config_eq_drc.bin"
#define EQ_DRC_LIB_NAME         "librkaudio_effect_eqdrc.so"
#define EQ_DRC_PARAMETER_LENGTH 500
#define EQ_DRC_RECORD_DATA      0
#define EQ_DRC_BYPASS           0

struct rc_eqdrc_func {
    void *(*init)(float *param, int sw_frm_len);
    void (*process)(void *st_ptr, short *f_in, short *f_out, short hw_chn_num, int sw_frm_len);
    void (*destroy)(void *st_ptr);
    void (*set_para)(void *st_ptr, float *param, short sw_frm_len);
    void (*get_para)(void *st_ptr, float *param, short sw_frm_len);
};

struct rc_eqdrc_ctx {
    struct rc_eqdrc_func api;
    void                *handler;
    void                *eqdrc;
    rc_s32              frames;
    pthread_mutex_t     lock;
    struct rc_eqdrc_notify_ctx *notify;
};

rc_s32 eqdrc_read_parameters(const char *uri, float *data, rc_s32 size)
{
    rc_s32 ret       = 0;
    rc_s32 read_size = 0;
    FILE  *file      = NULL;

    if (uri == NULL || data == NULL || size <= 0)
        return -1;

    file = fopen(uri, "rb");
    if (file != NULL) {
        read_size = fread(data, sizeof(float), size, file);
        if (read_size > 0)
            ret = 0;
        fclose(file);
    } else {
        RC_LOGE("load config file: %s fail, error=%s", uri, strerror(errno));
        ret = -1;
    }

    return ret;
}

static rc_s32 eqdrc_update_parameters(void *opt, char *uri)
{
    struct rc_eqdrc_ctx *ctx = (struct rc_eqdrc_ctx *)opt;
    float param[EQ_DRC_PARAMETER_LENGTH] = { 0.0 };
    rc_s32 ret = 0;

    ret = eqdrc_read_parameters(uri, param, EQ_DRC_PARAMETER_LENGTH);
    if (ret != 0) {
        RC_LOGE("%s:%d read parameter fail", __FUNCTION__, __LINE__);
        return -1;
    }

    if (ctx->api.set_para != NULL && ctx->eqdrc != NULL) {
        pthread_mutex_lock(&ctx->lock);
        ctx->api.set_para(ctx->eqdrc, param, ctx->frames);
        pthread_mutex_unlock(&ctx->lock);
    }

    return 0;
}

void *rc_eqdrc_create(rc_s32 format, rc_s32 frames)
{
    struct rc_eqdrc_ctx *ctx = NULL;
    rc_s32 ret = 0;
    char *uri = EQ_DRC_CONFIG_FILE;
    float param[EQ_DRC_PARAMETER_LENGTH] = { 0.0 };

    RC_LOGD("eq_drc_create format=%d, frames=%d", format, frames);
    RC_LOGD("eq_drc_create, load file %s", uri);
    /** check parameters */
    if (format != RC_AUDIO_SAMPLE_FMT_S16) {
        RC_LOGE("eq_drc_create, only support S16 format");
        return NULL;
    }

    ctx = (struct rc_eqdrc_ctx *)rc_calloc(sizeof(struct rc_eqdrc_ctx));
    if (ctx == NULL)
        return NULL;

    ctx->frames = frames;

    /** read config file */
    ret = eqdrc_read_parameters(uri, param, EQ_DRC_PARAMETER_LENGTH);
    if (ret != 0) {
        RC_LOGD("eqdrc read parameter fail");
        goto __FAIL;
    }

    ctx->handler = dlopen(EQ_DRC_LIB_NAME, RTLD_LAZY);
    if (!ctx->handler) {
        RC_LOGE("dlopen so failed %s", dlerror());
        goto __FAIL;
    }

    ctx->api.init     = (void* (*)(float *, int))dlsym(ctx->handler, "AudioPost_Init");
    ctx->api.process  = (void (*)(void *, short *, short *, short, int))
                                          dlsym(ctx->handler, "AudioPost_Process");
    ctx->api.destroy  = (void (*)(void *)) dlsym(ctx->handler, "AudioPost_Destroy");
    ctx->api.set_para = (void (*)(void*, float*, short))
                                          dlsym(ctx->handler, "AudioPost_SetPara");
    ctx->api.get_para = (void (*)(void*, float*, short))
                                          dlsym(ctx->handler, "AudioPost_GetPara");

    if (ctx->api.init == NULL || ctx->api.destroy == NULL ||
        ctx->api.process == NULL || ctx->api.set_para == NULL ||
        ctx->api.get_para == NULL) {
        RC_LOGE("failed to dlopen, error: %s", dlerror());
        goto __FAIL;
    }

    ctx->eqdrc = ctx->api.init(param, frames);
    if (ctx->eqdrc == NULL) {
        RC_LOGD("eqdrc init fail");
        goto __FAIL;
    }

    ctx->notify = rc_eqdrc_start_notify(uri, eqdrc_update_parameters, (void *)ctx);
    return (void *)ctx;

__FAIL:
    rc_eqdrc_destrory((void *)ctx);
    return NULL;
}

rc_s32 rc_eqdrc_destrory(void *eqdrc_ctx)
{
    struct rc_eqdrc_ctx *ctx = (struct rc_eqdrc_ctx *)eqdrc_ctx;

    if (ctx == NULL)
        return RC_ERR_ILLEGAL_PARAM;

    if (ctx->notify != NULL) {
        rc_eqdrc_stop_notify(ctx->notify);
        ctx->notify = NULL;
    }

    if (ctx->handler != NULL) {
        if (ctx->eqdrc != NULL) {
            ctx->api.destroy(ctx->eqdrc);
            ctx->eqdrc = NULL;
        }

        dlclose(ctx->handler);
        ctx->handler = NULL;
    }

    rc_free(ctx);

    return RC_OK;
}

rc_s32 rc_eqdrc_process(
        void *eqdrc_ctx, struct rc_aframe *src_frm, struct rc_aframe *dst_frm)
{
    struct rc_eqdrc_ctx *ctx = (struct rc_eqdrc_ctx *)eqdrc_ctx;
    rc_s16 *src_data = NULL;
    rc_s16 *dst_data = NULL;
    rc_u32 src_offset = 0;
    rc_s32 src_length = 0;
    rc_s32 src_frames = 0;
    rc_s32 src_channels = 0;
    rc_s32 dst_size = 0;

    if (ctx == NULL || ctx->eqdrc == NULL)
        return RC_ERR_NULL_PTR;

    if (src_frm == NULL || dst_frm == NULL)
        return RC_ERR_ILLEGAL_PARAM;

    src_offset = rc_aframe_get_offset(src_frm);
    src_length = rc_aframe_get_length(src_frm);
    src_channels = rc_aframe_get_channels(src_frm);
    src_frames = src_length / (src_channels * rc_get_bytes_per_sample(RC_AUDIO_SAMPLE_FMT_S16));
    if (src_frames != ctx->frames) {
        RC_LOGE("The input frames(%d) not equal to frames(%d) in init", src_frames, ctx->frames);
        return RC_ERR_UNSUPPORT;
    }
    dst_size = rc_aframe_get_size(dst_frm);
    if (dst_size < src_length) {
        RC_LOGE("The output size(%d) is smaller than input size(%d)", dst_size, src_length);
        return RC_ERR_NOBUF;
    }

    src_data = (rc_s16 *)((rc_u8 *)rc_aframe_get_data(src_frm) + src_offset);
    dst_data = (rc_s16 *)rc_aframe_get_data(dst_frm);

#if EQ_DRC_BYPASS
    memcpy(dst_data, src_data, src_length);
#else
    pthread_mutex_lock(&ctx->lock);
    ctx->api.process(ctx->eqdrc, src_data, dst_data, src_channels, src_frames);
    pthread_mutex_unlock(&ctx->lock);
#endif

    rc_aframe_clone_attr(dst_frm, src_frm);
    rc_aframe_set_offset(dst_frm, 0);
    rc_aframe_set_length(dst_frm, src_length);

    rc_aframe_set_length(src_frm, 0);
    rc_aframe_unref(src_frm);

    return RC_OK;
}
