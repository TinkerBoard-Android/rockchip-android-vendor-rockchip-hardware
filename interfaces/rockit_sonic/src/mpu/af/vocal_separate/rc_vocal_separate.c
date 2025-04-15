/*
 * Copyright (C) 2025 The Android Open Source Project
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

//#define LOG_NDEBUG 0
#define LOG_TAG "VocalSeparate"

#include "rc_vocal_separate.h"
#include <system/audio.h>
#include <unistd.h>
#include <fcntl.h>
#include <ctype.h>
#include <dlfcn.h>
#include <cutils/log.h>
#include <cutils/properties.h>
#include "rkaudio_vocal.h"
#include "rc_comm_af.h"
#include "rc_af_cmd.h"
#include "rc_errno.h"
#include "rc_log.h"
#include "rc_time.h"

#define MODEL_PATH              "/vendor/etc/RKNN_MSS_model_frameLen_1536_rk3588.rknn"
#define RK3528_MODEL_PATH       "/vendor/etc/rk3308_vocal_separation_v2_add_dataset.bin"
#define LIB_VOCAL_SEPARATE_NAME "librkaudio_effect_vocal.so"
#define DEBUG_RECORD            0

#define LOAD_AND_CHECK(h, api, name) \
    do { \
        api = (typeof(api))dlsym(h, name); \
        if (!api) { \
            RC_LOGE("load api(%s)fail:(%s)!!!", name, dlerror()); \
            goto load_exit; \
        } \
    } while (0)

static int load_vocal_sperate_lib(struct rc_vocal_separate_ctx *ctx)
{
    ctx->lib_handle = dlopen(LIB_VOCAL_SEPARATE_NAME, RTLD_LAZY);
    if (ctx->lib_handle == NULL) {
        RC_LOGE("load %s fail, error %s", LIB_VOCAL_SEPARATE_NAME, dlerror());
        return -1;
    }

    LOAD_AND_CHECK(ctx->lib_handle, ctx->func.init,   "rkaudio_vocal_separate_init");
    LOAD_AND_CHECK(ctx->lib_handle, ctx->func.deinit, "rkaudio_vocal_separate_destroy");
    LOAD_AND_CHECK(ctx->lib_handle, ctx->func.process, "rkaudio_vocal_separate_process");
    LOAD_AND_CHECK(ctx->lib_handle, ctx->func.bypass_process, "rkaudio_vocal_bypass_process");
    LOAD_AND_CHECK(ctx->lib_handle, ctx->func.get_param, "rkaudio_vocal_separate_param_get");
    LOAD_AND_CHECK(ctx->lib_handle, ctx->func.set_param, "rkaudio_vocal_separate_param_set");
    LOAD_AND_CHECK(ctx->lib_handle, ctx->func.model_init, "rkaudio_model_init");
    LOAD_AND_CHECK(ctx->lib_handle, ctx->func.model_destroy, "rkaudio_model_destroy");
    RC_LOGD("%s: load %s success", __FUNCTION__, LIB_VOCAL_SEPARATE_NAME);
    return RC_OK;

load_exit:
    if (ctx->lib_handle)
        dlclose(ctx->lib_handle);

    ctx->lib_handle = NULL;
    return RC_ERR_NULL_PTR;
}

static void rkvocal_update_attr(
        struct rc_vocal_separate_ctx *ctx,
        struct rc_audio_vocal_separate_attr *attr)
{
    ctx->param.vocal_level_0 = attr->vocal_level;
    ctx->param.guitar_level_0 = attr->guitar_level;
    ctx->param.drums_level_0 = attr->drums_level;
    ctx->param.other_level_0 = attr->others_level;

    ctx->param.vocal_level_1 = attr->vocal_level;
    ctx->param.guitar_level_1 = attr->guitar_level;
    ctx->param.drums_level_1 = attr->drums_level;
    ctx->param.other_level_1 = attr->others_level;

    ctx->param.vocal_level_2 = attr->vocal_level;
    ctx->param.guitar_level_2 = attr->guitar_level;
    ctx->param.drums_level_2 = attr->drums_level;
    ctx->param.other_level_2 = attr->others_level;

    ctx->param.sample_rate = attr->sample_rate;
	ctx->param.bit_persample = 16;

    memcpy(&ctx->attr, attr, sizeof(struct rc_audio_vocal_separate_attr));

    RC_LOGD("rkvocal_update_param, vocal = %d, guitar = %d, drum = %d, other = %d",
            ctx->param.vocal_level_0, ctx->param.guitar_level_0,
            ctx->param.drums_level_0, ctx->param.other_level_0);
}

rc_s32 rc_vocal_separate_init(struct rc_vocal_separate_ctx *ctx,
                              struct rc_audio_vocal_separate_attr *attr)
{
    rc_s32 ret = 0;

    ret = load_vocal_sperate_lib(ctx);
    if (ret != RC_OK)
        return ret;

    rc_mutex_init(&ctx->lock);

    rkvocal_update_attr(ctx, attr);

    ctx->vocal = ctx->func.init(attr->sample_rate, attr->in_chns,
                                attr->out_chns, attr->frames, &ctx->param);
    if (ctx->vocal == NULL) {
        RC_LOGE("init failed, rate=%d, in channels=%d, out channels=%d, frames = %d",
            attr->sample_rate, attr->in_chns, attr->out_chns, attr->frames);
        goto __FAIL;
    }

    ret = ctx->func.model_init(ctx->vocal, RK3528_MODEL_PATH);
    if (ret != RC_OK) {
        RC_LOGE("model init fail, ret %d", ret);
        goto __FAIL;
    }
    RC_LOGD("init success, rate=%d, in channels=%d, out channels=%d, frames = %d",
            attr->sample_rate, attr->in_chns, attr->out_chns, attr->frames);

    return RC_OK;
__FAIL:
    rc_vocal_separate_deinit(ctx);
    return RC_ERR_AF_NULL_PTR;
}

rc_s32 rc_vocal_separate_deinit(struct rc_vocal_separate_ctx *ctx)
{
    if (ctx == NULL)
        return RC_ERR_AF_NULL_PTR;

    if (ctx->vocal != NULL) {
        ctx->func.model_destroy(ctx->vocal);
        ctx->func.deinit(ctx->vocal);
        ctx->vocal = NULL;
    }

    rc_mutex_deinit(&ctx->lock);

    if (ctx->lib_handle != NULL) {
        dlclose(ctx->lib_handle);
        ctx->lib_handle = NULL;
    }

    return RC_OK;
}

rc_s32 rc_vocal_separate_process(struct rc_vocal_separate_ctx *ctx,
                                 struct rc_aframe *in_frm, struct rc_aframe *out_frm)
{
    rc_s16 *dst_data   = (rc_s16 *)rc_aframe_get_data(out_frm);
    rc_s16 *src_data   = (rc_s16 *)rc_aframe_get_data(in_frm);
    rc_s32 nb_frames   = rc_aframe_get_nb_frames(in_frm);
    rc_s32 in_length   = rc_aframe_get_length(in_frm);
    rc_s32 sample_size = in_length / 2;
    rc_s32 size = in_length;
    rc_s64 start = 0;
    rc_s64 end = 0;

    rc_mutex_lock(&ctx->lock);

    if (ctx->bypass) {
        memcpy(dst_data, src_data, in_length);
    } else {
        start = rc_time_get_relative_us();
        size = ctx->func.process(ctx->vocal, src_data, dst_data, NULL, sample_size);
        /** fix vocal separate output size error */
        size = nb_frames * ctx->attr.out_chns * sizeof(rc_s16);
        end = rc_time_get_relative_us();
    }

    RC_LOGV("bypass %d nb_frames %d out size %d sample_size %d cost us %lld",
        ctx->bypass, nb_frames, size, sample_size, end - start);

#if DEBUG_RECORD
    if (ctx->record_output_fp == NULL) {
        char file_name[128];

        snprintf(file_name, sizeof(file_name), "/data/vocal_output.pcm");
        ctx->record_output_fp = fopen(file_name, "wb");
    }
    if (ctx->record_output_fp != NULL) {
        fwrite(rc_aframe_get_data(out_frm), 1, size, ctx->record_output_fp);
        fflush(ctx->record_output_fp);
    }
#endif

    rc_aframe_clone_attr(out_frm, in_frm);
    rc_aframe_set_nb_frames(out_frm, nb_frames);
    rc_aframe_set_channels(out_frm, ctx->attr.out_chns);
    rc_aframe_set_length(out_frm, size);
    rc_aframe_set_length(in_frm, 0);
    rc_aframe_set_nb_frames(in_frm, 0);

    rc_mutex_unlock(&ctx->lock);

    return RC_OK;
}

rc_s32 rc_vocal_separate_set_param(struct rc_vocal_separate_ctx *ctx, RKAudioMusicParam *param)
{
    rc_s32 ret = -1;

    if (ctx != NULL && ctx->vocal != NULL && ctx->func.set_param)
        ret = ctx->func.set_param(ctx->vocal, (void *)param);

    return ret;
}

int rc_vocal_separate_control(struct rc_vocal_separate_ctx *ctx, rc_s32 cmd, void *args)
{
    int ret = 0;

    switch (cmd) {
    case RC_AF_CMD_VOCAL_SET_ATTR: {
        struct rc_audio_vocal_separate_attr *attr = (struct rc_audio_vocal_separate_attr *)args;
        rc_mutex_lock(&ctx->lock);

        /** reopen vocal separate when channels change */
        if (attr->in_chns != ctx->attr.in_chns ||
                attr->out_chns != ctx->attr.out_chns) {
            if (ctx->vocal != NULL) {
                ctx->func.model_destroy(ctx->vocal);
                ctx->func.deinit(ctx->vocal);
                ctx->vocal = NULL;
            }

            ctx->vocal = ctx->func.init(attr->sample_rate, attr->in_chns,
                                attr->out_chns, attr->frames, &ctx->param);
            if (ctx->vocal == NULL) {
                RC_LOGE("init failed, rate=%d, in channels=%d, out channels=%d, frames = %d",
                attr->sample_rate, attr->in_chns, attr->out_chns, attr->frames);
                goto __FAILED;
            }

            ret = ctx->func.model_init(ctx->vocal, RK3528_MODEL_PATH);
            if (ret != RC_OK) {
                RC_LOGE("model init fail, ret %d", ret);
                goto __FAILED;
            }
        }
        rkvocal_update_attr(ctx, attr);

        ret = rc_vocal_separate_set_param(ctx, &ctx->param);

        rc_mutex_unlock(&ctx->lock);
    } break;
    case RC_AF_CMD_VOCAL_GET_ATTR: {
        struct rc_audio_vocal_separate_attr *attr = (struct rc_audio_vocal_separate_attr *)args;

        memcpy(attr, &ctx->attr, sizeof(struct rc_audio_vocal_separate_attr));
    } break;
    default:
        break;
    }

__FAILED:
    return ret;
}
