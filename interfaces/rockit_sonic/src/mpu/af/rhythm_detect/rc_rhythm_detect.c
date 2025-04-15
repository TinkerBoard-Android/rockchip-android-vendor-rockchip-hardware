/* Copyright 2024 Rockchip Electronics Co. LTD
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
#define LOG_TAG "rc_rhythm_detect"

#include <unistd.h>
#include <stdio.h>
#include <string.h>

#include "rc_rhythm_detect.h"

#include "rc_comm_audio.h"
#include "rc_malloc.h"
#include "rc_log.h"
#include "rc_common.h"
#include "rc_errno.h"
#include "rc_time.h"
#include "rc_samplefmt.h"
#include "rc_allocator.h"
#include "rc_af_cmd.h"

#define RHYTHM_ENV_RESULT_FRMAE_MS      16
#define DEBUG_FLAG                      0

static struct rc_aframe *rhythm_buffer_alloc(rc_s32 size)
{
    struct rc_aframe *frame = NULL;
    struct rc_memory *mem = NULL;
    struct rc_alloc_cfg cfg;

    mem = rc_memory_create();
    if (!mem)
        return NULL;

    memset(&cfg, 0, sizeof(cfg));
    cfg.size = size;
    if (rc_allocator_alloc(rc_allocator_get(RC_ALLOC_TYPE_MALLOC), &cfg, mem)) {
        rc_memory_unref(mem);
        return NULL;
    }

    frame = rc_aframe_create(mem);

    return frame;
}

static rc_s32 rhythm_init_ctx(struct rc_rhythm_ctx *ctx, struct rc_audio_rhythm_attr *attr)
{
    rc_s32 ret = RC_OK;
    rc_s32 frames = 0;

    ret = rc_mutex_init(&ctx->lock);
    if (ret != RC_OK)
        goto __FAILED;

    ret = rc_sem_init(&ctx->sem, 0);
    if (ret != RC_OK)
        goto __FAILED;
    
    ctx->param = rc_calloc(sizeof(RKrhythmParam));

    ctx->config.sample_rate = attr->sample_rate;
    ctx->config.channels = attr->channels;
    ctx->config.format = attr->format;
    snprintf(ctx->config.uri, sizeof(ctx->config.uri), "%s", attr->uri);

    if (ctx->config.format != RC_AUDIO_SAMPLE_FMT_S16 &&
        ctx->config.format != RC_AUDIO_SAMPLE_FMT_S32) {
        RC_LOGE("only support s16 or s32,, format=%d not support", ctx->config.format);
        return RC_ERR_UNSUPPORT;
    }

    if (1 || attr->frames == 0) {
        // support 768/2 /3 /4 /...  result is integer is ok
        switch (attr->sample_rate) {
          case 8000:
            frames = 128;
            break;
          case 16000:
            frames = 256;
            break;
          case 24000:
            frames = 384;
            break;
          case 32000:
            frames = 512;
            break;
          case 44100:
            frames = 704;
            break;
          case 48000:
            frames = 768;
            break;
          case 96000:
            frames = 1536;
            break;
          default:
            RC_LOGE("sample_rate=%d not support", attr->sample_rate);
            return RC_ERR_UNSUPPORT;
        }
        ctx->config.frames = frames;
    } else {
        ctx->config.frames = attr->frames;
    }
    
    ctx->param->uri = (char *)ctx->config.uri;
    ctx->config.bits = 8 * rc_get_bytes_per_sample(ctx->config.format);
    ctx->config.frame_size = ctx->config.channels * rc_get_bytes_per_sample(ctx->config.format);
    ctx->size = ctx->config.frame_size * frames;
    RC_LOGD("rhythm init info:");
    RC_LOGD("src paramter: (%d Hz %d ch format=%d frame_size=%d proc size=%d frames=%d)",
            ctx->config.sample_rate, ctx->config.channels, ctx->config.format,
            ctx->config.frame_size, ctx->size, ctx->config.frames);

    ctx->rhythm_ctx = rc_rkaudio_rhythm_init(ctx->config.sample_rate, ctx->config.bits,
                                             ctx->config.channels, ctx->param);
    if (ctx->rhythm_ctx == NULL) {
        RC_LOGE("rc_rkaudio_rhythm_init init fail");
        return RC_ERR_NOT_READY;
    }
    rc_rkaudio_rhythm_param_printf(ctx->param);

    if (ctx->param->model_en & EN_LEVEL_DETECT) {
        ctx->level_param = (RKLDetectParam *)ctx->param->level_para;
        ctx->level_freq  = rc_rkaudio_rhythm_address_invoke(ctx->rhythm_ctx, LevelFreq);
        ctx->level_power = rc_rkaudio_rhythm_address_invoke(ctx->rhythm_ctx, LevelPower);

        ctx->result.level_detect_band_cnt = ctx->level_param->band_num;
        ctx->result.level_detect_freq =
                (rc_float *)rc_calloc(sizeof(rc_float) * ctx->level_param->band_num);
        ctx->result.level_detect_power =
                (rc_float *)rc_calloc(sizeof(rc_float) * ctx->level_param->band_num);
    }
    if (ctx->param->model_en & EN_ENV_DETECT) {
        ctx->env_param = (RKEnvDetectParam *)ctx->param->env_para;
        ctx->env_freq  = rc_rkaudio_rhythm_address_invoke(ctx->rhythm_ctx, EnvFreq);
        ctx->env_track = rc_rkaudio_rhythm_address_invoke(ctx->rhythm_ctx, EnvTrack);

        ctx->result.envelope_detect_band_cnt = ctx->env_param->band_num;
        ctx->result.envelope_detect_freq =
                (rc_float *)rc_calloc(sizeof(rc_float) * ctx->env_param->band_num);
        /** NOTE:
         * env result is 16ms, if we send 32ms data, last 16ms result cover the first 16ms result.
         */
        ctx->result.envelope_detect_track_cnt =
                RHYTHM_ENV_RESULT_FRMAE_MS * ctx->config.sample_rate / 1000;
        ctx->result.envelope_detect_track =
                (rc_float *)rc_calloc(sizeof(rc_float) * ctx->result.envelope_detect_track_cnt);
    }
    ctx->result.index = 0;
    ctx->buffer = rhythm_buffer_alloc(ctx->size);

    memset(&ctx->pcfg, 0, sizeof(struct rc_buffer_pool_cfg));
    ctx->pcfg.allocator = rc_allocator_get(RC_ALLOC_TYPE_MALLOC);
    ctx->pcfg.type = RC_BUFFER_TYPE_AFRAME;
    ctx->pcfg.initial_count = 4;
    ctx->pcfg.max_count = 4;
    ctx->pcfg.size = ctx->size * 4;

    ctx->pool = rc_buffer_pool_create(&ctx->pcfg);
    if (!ctx->pool) {
        ret = RC_ERR_NOMEM;
        goto __FAILED;
    }

    ret = rc_queue_init(&ctx->frm_queue, 100);
    if (ret != RC_OK)
        goto __FAILED;

    return RC_OK;
__FAILED:
    rc_sem_deinit(&ctx->sem);
    rc_queue_deinit(&ctx->frm_queue);
    rc_mutex_deinit(&ctx->lock);
    if (ctx->pool) {
        rc_buffer_pool_unref(ctx->pool);
        ctx->pool = NULL;
    }
    if (ctx->buffer) {
        rc_aframe_unref(ctx->buffer);
        ctx->buffer = NULL;
    }
    if (ctx->rhythm_ctx) {
        rc_rkaudio_rhythm_destory(ctx->rhythm_ctx);
        ctx->rhythm_ctx = NULL;
    }
    rc_safe_free(ctx->param);
    rc_safe_free(ctx->result.level_detect_freq);
    rc_safe_free(ctx->result.level_detect_power);
    rc_safe_free(ctx->result.envelope_detect_freq);
    rc_safe_free(ctx->result.envelope_detect_track);

    return ret;
}

static rc_s32 rhythm_prepare_datas(
        struct rc_rhythm_ctx *ctx, struct rc_aframe *src, struct rc_aframe *dst)
{
    rc_u8  *in_base    = rc_aframe_get_data(src);
    rc_u32  in_offset  = rc_aframe_get_offset(src);
    rc_u32  in_len     = rc_aframe_get_length(src);
    rc_u8  *in_data    = in_base + in_offset;

    rc_u8  *out_base   = rc_aframe_get_data(dst);
    rc_u32  out_len    = rc_aframe_get_length(dst);
    rc_u8  *out_data   = out_base + out_len;
    rc_u32  data_size  = ctx->size;

    /** already cache parts of datas */
    if (out_len > 0) {
        rc_s32 copy_size = rc_min(in_len, data_size - out_len);
        memcpy(out_data, in_data, copy_size);
        rc_aframe_set_offset(dst, 0);
        rc_aframe_set_length(dst, copy_size + out_len);
        rc_aframe_set_offset(src, in_offset + copy_size);
        rc_aframe_set_length(src, in_len - copy_size);
        rc_aframe_clone_attr(dst, src);
        /** return RC_ERR_NOBUF to get more datas */
        if (rc_aframe_get_length(dst) < data_size)
            return RC_ERR_NOBUF;
    } else {
        if (in_len < data_size) {
            memcpy(out_data, in_data, in_len);
            rc_aframe_set_offset(dst, 0);
            rc_aframe_set_length(dst, in_len);
            rc_aframe_set_offset(src, 0);
            rc_aframe_set_length(src, 0);
            rc_aframe_clone_attr(dst, src);
            /** return RC_ERR_NOBUF to get more datas */
            return RC_ERR_NOBUF;
        }
    }

    return RC_OK;
}

static rc_s32 rhythm_process(
        struct rc_rhythm_ctx *ctx, struct rc_aframe *src, struct rc_aframe *dst)
{
    rc_u32  src_offset = rc_aframe_get_offset(src);
    rc_u8  *src_base = rc_aframe_get_data(src);
    rc_s16 *src_data = (rc_s16 *)(src_base + src_offset);
    rc_s32  out_size = 0;
    rc_s32  len = 0;

    rc_mutex_lock(&ctx->lock);

    /** must keep audio data continue */
    out_size = rc_rkaudio_rhythm_short(ctx->rhythm_ctx, src_data, NULL,
                                       ctx->config.frames * ctx->config.channels);
    if (out_size) {
        if (ctx->param->model_en & EN_DRUM)
            ctx->result.drum_state = rc_rkaudio_rhythm_state_invoke(ctx->rhythm_ctx, Drumtype);

        if (ctx->param->model_en & EN_LEVEL_DETECT) {
            len = sizeof(rc_float) * ctx->result.level_detect_band_cnt;
            memcpy(ctx->result.level_detect_freq, ctx->level_freq, len);
            memcpy(ctx->result.level_detect_power, ctx->level_power, len);
        }

        if (ctx->param->model_en & EN_ENV_DETECT) {
            len = sizeof(rc_float) * ctx->result.envelope_detect_band_cnt;
            memcpy(ctx->result.envelope_detect_freq, ctx->env_freq, len);
            len = sizeof(rc_float) * ctx->result.envelope_detect_track_cnt;
            memcpy(ctx->result.envelope_detect_track, ctx->env_track, len);
        }

        if (ctx->result.drum_state) {
            RC_LOGE("xxxxxxxxxxxxx drum");
        }
#if DEBUG_FLAG
        RC_LOGD("===================dump start=================");
        if (ctx->result.drum_state == DRUM_EXIST) {
            RC_LOGD("drum");
        }
        for (rc_s32 i = 0; i < ctx->result.level_detect_band_cnt; i++) {
            RC_LOGD("level band[%d] freq[%f] power[%f]",
                     i, ctx->result.level_detect_freq[i], ctx->result.level_detect_power[i]);
        }
        for (rc_s32 i = 0; i < ctx->result.envelope_detect_band_cnt; i++) {
            RC_LOGD("env band[%d] freq[%f]", i, ctx->result.envelope_detect_freq[i]);
        }
        for (rc_s32 i = 0; i < ctx->result.envelope_detect_track_cnt / 2;
            i += ctx->result.envelope_detect_track_cnt / 10) {
            RC_LOGD("env track[%d] = [%f]", i, ctx->result.envelope_detect_track[i]);
        }
        RC_LOGD("===================dump end=================");
#endif
        ctx->result.index++;
    }

    /** NOTE: algo inner is 16ms, if we send 2ms data, it's get result after 8 times process. */
    if (dst) {
        rc_s16 *dst_data = (rc_s16 *)rc_aframe_get_data(dst);
        rc_aframe_clone_attr(dst, src);
        memcpy(dst_data, src_data, ctx->size);
        rc_aframe_set_offset(dst, 0);
        rc_aframe_set_length(dst, ctx->size);
    }

    rc_mutex_unlock(&ctx->lock);

    return RC_OK;
}

static void *rhythm_detect_process_loop(void *param)
{
    struct rc_rhythm_ctx *ctx = (struct rc_rhythm_ctx *)param;
    rc_s32 ret = RC_OK;
    struct rc_aframe *frame = NULL;
    struct rc_aframe *cache_buf = ctx->buffer;
    rc_u32 src_offset = 0;
    rc_u32 src_length = 0;

    if (NULL == ctx->rhythm_ctx) {
        RC_LOGE("found no context for detect");
        return NULL;
    }

    while (!ctx->detect_thd_quit) {
        rc_sem_wait(&ctx->sem);

        frame = (struct rc_aframe *)rc_queue_pop(&ctx->frm_queue);
        if (frame == NULL) {
            continue;
        }

__AGAIN:
        if (ctx->invoked) {
            /**
             * Wait for invoked, avoid rt thread hold lock long time, invoked thread
             * can't execute.
             */
            rc_time_usleep(100);
            goto __AGAIN;
        }

        src_offset = rc_aframe_get_offset(frame);
        src_length = rc_aframe_get_length(frame);

        ret = rhythm_prepare_datas(ctx, frame, cache_buf);
        if (ret == RC_OK) {
            struct rc_aframe *in_buf = NULL;

            if (rc_aframe_get_length(cache_buf) > 0)
                in_buf = cache_buf;
            else
                in_buf = frame;
            rhythm_process(ctx, in_buf, NULL);
            if (in_buf == cache_buf) {
                rc_aframe_set_offset(cache_buf, 0);
                rc_aframe_set_length(cache_buf, 0);
            } else {
                rc_aframe_set_offset(frame, src_offset + ctx->size);
                rc_aframe_set_length(frame, src_length - ctx->size);
            }
        }
        if (rc_aframe_get_length(frame) > 0)
            goto __AGAIN;
        else
            rc_aframe_unref(frame);
    }

    return NULL;
}

static rc_s32 rhythm_create_detect_thd(struct rc_rhythm_ctx *ctx)
{
    rc_s32 ret = RC_OK;

    if (ctx->detect_thd.thread != NULL) {
        return RC_OK;
    }

    ctx->detect_thd_quit = 0;
    ret = rc_thread_init(&ctx->detect_thd, rhythm_detect_process_loop,
                         ctx, "af_rhythm_detect");
    if (ret != RC_OK) {
        RC_LOGE("failed to create rhythm detect thread. ret 0x%x", ret);
        return ret;
    }

    rc_thread_start(&ctx->detect_thd);
    RC_LOGD("rhythm detect thread start.");

    return RC_OK;
}

static rc_s32 rhythm_destroy_detect_thd(struct rc_rhythm_ctx *ctx)
{
    if (!ctx->detect_thd.thread)
        return RC_OK;

    ctx->detect_thd_quit = 1;
    rc_sem_post(&ctx->sem);
    rc_thread_stop(&ctx->detect_thd);
    rc_thread_deinit(&ctx->detect_thd);

    return RC_OK;
}

rc_s32 rc_rhythm_impl_create(struct rc_audio_rhythm_attr *attr, struct rc_rhythm_ctx **rhythm_ctx)
{
    struct rc_rhythm_ctx *ctx = NULL;
    rc_s32 ret = RC_OK;

    ctx = (struct rc_rhythm_ctx *)rc_calloc(sizeof(struct rc_rhythm_ctx));
    if (ctx == NULL)
        return RC_ERR_NOMEM;

    ret = rhythm_init_ctx(ctx, attr);
    if (ret != RC_OK) {
        RC_LOGE("rhythm init ctx failed! ret 0x%x", ret);
        goto __FAILED;
    }
 
    ret = rhythm_create_detect_thd(ctx);
    if (ret != RC_OK) {
        RC_LOGE("rhythm create detect thd failed! ret 0x%x", ret);
        goto __FAILED;
    }
    *rhythm_ctx = ctx;
    RC_LOGD("create audio rhythm detect filter success.");

    return RC_OK;
__FAILED:
    if (ctx)
        rc_free(ctx);
    return ret;
}

rc_s32 rc_rhythm_impl_destroy(struct rc_rhythm_ctx **rhythm_ctx)
{
    struct rc_aframe *frame = NULL;
    struct rc_rhythm_ctx *ctx = *rhythm_ctx;

    rhythm_destroy_detect_thd(ctx);

    if (ctx->pool) {
        rc_buffer_pool_unref(ctx->pool);
        ctx->pool = NULL;
    }

    while (rc_queue_size(&ctx->frm_queue)) {
        frame = (struct rc_aframe *)rc_queue_pop(&ctx->frm_queue);
        rc_aframe_unref(frame);
    }

    rc_safe_free(ctx->result.level_detect_freq);
    rc_safe_free(ctx->result.level_detect_power);
    rc_safe_free(ctx->result.envelope_detect_freq);
    rc_safe_free(ctx->result.envelope_detect_track);

    if (ctx->rhythm_ctx) {
        rc_rkaudio_rhythm_destory(ctx->rhythm_ctx);
        ctx->rhythm_ctx = NULL;
    }
    rc_sem_deinit(&ctx->sem);
    rc_queue_deinit(&ctx->frm_queue);
    rc_mutex_deinit(&ctx->lock);

    if (ctx->buffer) {
        rc_aframe_unref(ctx->buffer);
        ctx->buffer = NULL;
    }
    rc_safe_free(ctx->param);
    rc_safe_free(ctx);
    *rhythm_ctx = NULL;

    return RC_OK;
}

rc_s32 rc_rhythm_impl_process(
        struct rc_rhythm_ctx *ctx, struct rc_aframe *src_frm, struct rc_aframe *dst_frm)
{
    rc_s32  ret            = RC_OK;
    rc_u8  *src_base       = rc_aframe_get_data(src_frm);
    rc_u32  src_offset     = rc_aframe_get_offset(src_frm);
    rc_u32  src_length     = rc_aframe_get_length(src_frm);
    void   *src_data       = (void *)(src_base + src_offset);
    rc_s32  eos            = rc_aframe_has_flag(src_frm, RC_BUFFER_FLAG_EOS);
    rc_s32  sample_rate    = rc_aframe_get_sample_rate(src_frm);
    struct rc_aframe *async_frame = NULL;

    if (sample_rate != ctx->config.sample_rate) {
        RC_LOGE("config sample_rate(%d) not equal to sample_rate of input(%d)",
                 ctx->config.sample_rate, sample_rate);
    }

    if (rc_aframe_get_size(dst_frm) < src_length) {
        RC_LOGE("dst frame size(%d) is not enough, need %d",
                    rc_aframe_get_size(dst_frm), src_length);
        goto __DONE;
    }

    rc_aframe_clone_attr(dst_frm, src_frm);
    if (eos) {
        rc_aframe_set_offset(dst_frm, 0);
        rc_aframe_set_length(dst_frm, 0);
        rc_aframe_add_flag(dst_frm, RC_BUFFER_FLAG_EOS);
        RC_LOGD("rhythm process reach eos");
        goto __DONE;
    }

    memcpy(rc_aframe_get_data(dst_frm), src_data, src_length);
    rc_aframe_set_offset(dst_frm, 0);
    rc_aframe_set_length(dst_frm, src_length);

    ret = rc_buffer_pool_request(ctx->pool, rc_pool_buf_wrapper(async_frame));
    if (ret != RC_OK || !async_frame)
        goto __DONE;

    if (rc_aframe_get_size(async_frame) < src_length) {
        RC_LOGE("async frame size(%d) is not enough, need %d",
                    rc_aframe_get_size(async_frame), src_length);
        goto __DONE;
    }

    memcpy(rc_aframe_get_data(async_frame), src_data, src_length);
    rc_aframe_clone_attr(async_frame, src_frm);
    rc_aframe_set_offset(async_frame, 0);
    rc_aframe_set_length(async_frame, src_length);
    rc_queue_push(&ctx->frm_queue, async_frame);
    rc_sem_post(&ctx->sem);

__DONE:
    rc_aframe_set_offset(src_frm, 0);
    rc_aframe_set_length(src_frm, 0);
    rc_aframe_unref(src_frm);

    return RC_OK;
}

rc_s32 rc_rhythm_impl_control(
        struct rc_rhythm_ctx *ctx, rc_s32 cmd, void *args)
{
    // notify rt thread give up lock.
    ctx->invoked = 1;
    rc_mutex_lock(&ctx->lock);
    ctx->invoked = 0;

    switch (cmd) {
    case RC_AF_CMD_RHYTHM_QUERY_RESULT: {
        struct rc_audio_rhythm_result *result = (struct rc_audio_rhythm_result *)args;

        memcpy(result, &ctx->result, sizeof(struct rc_audio_rhythm_result));
    } break;
    default:
        RC_LOGE("unsupported cmd %d", cmd);
        rc_mutex_unlock(&ctx->lock);
        return RC_ERR_UNSUPPORT;
    }
    rc_mutex_unlock(&ctx->lock);

    return RC_OK;
}
