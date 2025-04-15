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
 * rimon.xu@rock-chips.com
 */

#define LOG_TAG "karaok_stream"
// #define LOG_NDEBUG 0

#include <sys/resource.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include <pthread.h>
#include <utils/Log.h>

#include "rk_karaok_strm.h"
#include "rk_comm_karaok.h"

#include "rc_audio.h"
#include "rc_thread.h"
#include "rc_time.h"
#include "rc_queue.h"
#include "rc_malloc.h"
#include "rc_mpu_af.h"
#include "rc_mpu_ai.h"
#include "rc_mpu_ao.h"
#include "rc_env.h"
#include "rc_log.h"

#ifdef CONFIG_OS_ANDROID
#include <system/thread_defs.h>
#include <cutils/properties.h>
#include "tinyalsa/asoundlib.h"
#include <processgroup/sched_policy.h>
#include "rc_samplefmt.h"
#endif

#define KARAOK_RECORD_MUSIC     0
#define KARAOK_STUDIO_URI       "/vendor/etc/android_karaoke_v0.1.bin"
#define KARAOK_RHYTHM_URI       "/vendor/etc/config_rhythm_player.json"

static rc_u32 s_howling_enable = 0;
static rc_u32 s_rkstudio_enable = 0;
static rc_u32 s_rhythm_enable = 0;
static rc_u32 s_force_channels = 0;
static int s_inited = 0;

/** fixed studio process id */
#define STUDIO_PROC_ID         3

enum rk_karaok_out_chn_id {
    OUTPUT_CHNID_MUSIC = 0,
    OUTPUT_CHNID_MIC   = 1,
};

enum rk_karaok_oux_proc_id {
    OUT_MIX_PROC_ID         = 0,
    OUT_MUSIC_RSMPL_PROC_ID = 1,
    OUT_MIC_RSMPL_PROC_ID   = 2,
    OUT_STUDIO_PROC_ID      = 3,
};

enum rk_karaok_music_proc_id {
    MUSIC_VOCAL_SEP_PROC_ID = 0,
    MUSIC_RHYTHM_PROC_ID    = 1,
    MUSIC_STUDIO_PROC_ID    = 3,
};

enum rk_karaok_mic_proc_id {
    MIC_RESAMPLE_PROC_ID    = 0,
    MIC_MICREF_PROC_ID      = 1,
    MIC_HOWLING_PROC_ID     = 2,
    MIC_STUDIO_PROC_ID      = 3,
};

struct rk_karaok_card_info {
    struct rc_aio_sound_attr cfg;
    void *aio_device;
};

struct rk_karaok_stream {
    pthread_mutex_t lock;
    enum rk_karaok_strm_type type;
    struct rc_aio_sound_attr default_cfg;
    struct rk_karaok_card_info infos[RK_KARAOK_OUT_CHN_MAX];
    int               use_thread;
    int               af_count;
    struct rc_af_ctx *process[KARAOK_MAX_PROC];

    int               thread_quit;
    struct rc_thread  thread;
    struct rc_aframe *infrm;

    pthread_mutex_t  *output_lock;
    struct rc_queue  *output_queue;

    /** for output stream */
    pthread_mutex_t   mic_lock;
    struct rc_queue   mic_queue;
    pthread_mutex_t   music_lock;
    struct rc_queue   music_queue;

    /** for mic stream howling */
    pthread_mutex_t   ref_lock;
    struct rc_queue   ref_queue;

    FILE *record_music_fp;
    FILE *record_output_fp;
};

static void *karaok_create_resample(struct rc_audio_attr *in, struct rc_audio_attr *out)
{
    int ret = 0;
    struct rc_af_attr attr;
    struct rc_af_ctx *ctx = NULL;

    memset(&attr, 0, sizeof(struct rc_af_attr));
    attr.type = RC_AF_TYPE_RESAMPLE;
    attr.input_buf_cnt = 1;
    attr.output_buf_cnt = 2;
    attr.output_buf_size = 512*1024;
    memcpy(&attr.smp.input, in, sizeof(struct rc_audio_attr));
    memcpy(&attr.smp.output, out, sizeof(struct rc_audio_attr));

    ret = rc_mpu_af_create(&ctx, &attr);
    if (ret != RC_OK || ctx == NULL) {
        ALOGE("create resample fail");
        return NULL;
    }

    return ctx;
}

static void *karaok_create_howling(struct rk_karaok_stream *stream)
{
    int ret = 0;
    struct rc_af_attr attr;
    struct rc_af_ctx *ctx = NULL;

    memset(&attr, 0, sizeof(struct rc_af_attr));
    attr.type = RC_AF_TYPE_HOWLING;
    attr.input_buf_cnt = 1;
    attr.output_buf_cnt = 10;
    attr.output_buf_size = 8 * 1024;
    attr.howling.sample_rate = stream->infos[0].cfg.sample_rate;
    attr.howling.channels = stream->infos[0].cfg.channels * 2;
    attr.howling.channel_layout = rc_audio_get_default_layout(stream->infos[0].cfg.channels);
    attr.howling.rec_channel_layout = rc_audio_get_default_layout(stream->infos[0].cfg.channels);
    attr.howling.ref_channel_layout = 1 << 2 | 1 << 3;
    attr.howling.bypass = 0;
    attr.howling.frames = RK_KARAOK_PERIOD_SIZE;
    attr.howling.pass_through_rec_ref = 0;
    attr.howling.fmt = stream->infos[0].cfg.format;

    ret = rc_mpu_af_create(&ctx, &attr);
    if (ret != RC_OK || ctx == NULL) {
        ALOGE("create howling fail");
        return NULL;
    }

    return ctx;
}

static void *karaok_create_micref(struct rk_karaok_stream *stream)
{
    int ret = 0;
    struct rc_af_attr attr;
    struct rc_af_ctx *ctx = NULL;

    memset(&attr, 0, sizeof(struct rc_af_attr));
    attr.type = RC_AF_TYPE_MICREF;
    attr.input_buf_cnt = 1;
    attr.output_buf_cnt = 2;
    attr.output_buf_size = 8*1024;
    attr.micref.mix_frames = RK_KARAOK_PERIOD_SIZE;
    attr.micref.output_chn = stream->infos[0].cfg.channels * 2;
    attr.micref.rec_layout = rc_audio_get_default_layout(stream->infos[0].cfg.channels);
    /** TODO: ref channel need set by ref */
    attr.micref.ref_layout = 1 << 2 | 1 << 3;// rc_audio_get_default_layout(2);

    ret = rc_mpu_af_create(&ctx, &attr);
    if (ret != RC_OK || ctx == NULL) {
        ALOGE("create micref fail");
        return NULL;
    }

    return ctx;
}

static void *karaok_create_mixer(struct rk_karaok_stream *stream)
{
    int ret = 0;
    struct rc_af_attr attr;
    struct rc_af_ctx *ctx = NULL;

    memset(&attr, 0, sizeof(struct rc_af_attr));
    attr.type = RC_AF_TYPE_MIXER;
    attr.input_buf_cnt = 1;
    attr.output_buf_cnt = 1;
    attr.output_buf_size = 512*1024;
    attr.mix.stream_count = 2;  // music + voice
    attr.mix.frames = stream->default_cfg.period_size;
    attr.mix.input.sample_rate = stream->default_cfg.sample_rate;
    attr.mix.input.channels = stream->default_cfg.channels;
    attr.mix.input.fmt = stream->default_cfg.format;

    ret = rc_mpu_af_create(&ctx, &attr);
    if (ret != RC_OK || ctx == NULL) {
        ALOGE("create mixer failed.");
        return NULL;
    }

    stream->af_count++;
    return ctx;
}

static void *karaok_create_rkstudio(struct rk_karaok_stream *stream, rc_s32 core_id)
{
    int ret = 0;
    struct rc_af_attr attr;
    struct rc_af_ctx *ctx = NULL;

    memset(&attr, 0, sizeof(struct rc_af_attr));
    attr.type = RC_AF_TYPE_RKSTUDIO;
    attr.input_buf_cnt = 1;
    attr.output_buf_cnt = 2;
    attr.output_buf_size = 512*1024;
    attr.rkstudio.core_id = core_id;
    attr.rkstudio.format = stream->default_cfg.format;
    attr.rkstudio.frames = stream->default_cfg.period_size;
    attr.rkstudio.sample_rate = stream->default_cfg.sample_rate;
    snprintf(attr.rkstudio.uri, sizeof(attr.rkstudio.uri), KARAOK_STUDIO_URI);

    ret = rc_mpu_af_create(&ctx, &attr);
    if (ret != RC_OK || ctx == NULL) {
        ALOGE("create rkstudio failed.");
        return NULL;
    }

    stream->af_count++;
    return ctx;
}

static void *karaok_create_rhythm_detect(struct rk_karaok_stream *stream)
{
    int ret = 0;
    struct rc_af_attr attr;
    struct rc_af_ctx *ctx = NULL;

    memset(&attr, 0, sizeof(struct rc_af_attr));
    attr.type = RC_AF_TYPE_RHYTHM;
    attr.input_buf_cnt = 1;
    attr.output_buf_cnt = 2;
    attr.output_buf_size = 512*1024;
    attr.rhythm.sample_rate = stream->default_cfg.sample_rate;
    attr.rhythm.channels = stream->default_cfg.channels;
    attr.rhythm.frames = stream->default_cfg.period_size;
    attr.rhythm.format = stream->default_cfg.format;
    snprintf(attr.rhythm.uri, sizeof(attr.rhythm.uri), KARAOK_RHYTHM_URI);

    ret = rc_mpu_af_create(&ctx, &attr);
    if (ret != RC_OK || ctx == NULL) {
        ALOGE("create rkstudio failed.");
        return NULL;
    }

    stream->af_count++;
    return ctx;
}

static void karaok_release_frame(void *item)
{
    struct rc_aframe *frm = (struct rc_aframe *)item;

    if (frm != NULL)
        rc_aframe_unref(frm);
}

static bool karaok_need_resample(struct rc_aframe *frame, int out_rate,
                                 int out_chn, enum rc_audio_sample_fmt out_fmt,
                                 struct rc_audio_attr *in_attr, struct rc_audio_attr *out_attr)
{
    if (frame == NULL)
        return false;

    in_attr->fmt = rc_aframe_get_sample_fmt(frame);
    in_attr->channels = rc_aframe_get_channels(frame);
    in_attr->sample_rate = rc_aframe_get_sample_rate(frame);
    out_attr->fmt = out_fmt;
    out_attr->channels = out_chn;
    out_attr->sample_rate = out_rate;

    if (in_attr->fmt != out_attr->fmt ||
        in_attr->channels != out_attr->channels ||
        in_attr->sample_rate != out_attr->sample_rate) {
        RC_LOGD("frame rate = %d, fmt = %d, channels = %d",
            in_attr->sample_rate, in_attr->fmt, in_attr->channels);

        RC_LOGD("target rate = %d, fmt = %d, channels = %d",
            out_attr->sample_rate, out_attr->fmt, out_attr->channels);
        return true;
    }

    return false;
}

static rc_s32 karaok_aframe_resample(struct rc_af_ctx *resample,
      struct rc_aframe *input, struct rc_aframe **output)
{
    if (resample == NULL || input == NULL)
        return -1;

    rc_mpu_af_send_frame(resample, 0, input);
    rc_mpu_af_get_frame(resample, 0,  output);
    return 0;
}

static int karaok_output_mixer_send_frame(struct rc_af_ctx *mixer,
                                    int chn_id, struct rc_aframe *input)
{
    int ret = 0;

    if (mixer == NULL || input == NULL)
        return -1;

    ret = rc_mpu_af_send_frame(mixer, chn_id, input);
    return ret;
}

static int karaok_output_get_music(struct rk_karaok_stream *stream)
{
    int ret = 0;
    struct rc_aframe *music = NULL;
    struct rc_aframe *output = NULL;
    struct rc_audio_attr in_attr = { 0 };
    struct rc_audio_attr out_attr = { 0 };
    struct rc_aio_sound_attr *cfg = &stream->default_cfg;

    pthread_mutex_lock(&stream->music_lock);
    music = (struct rc_aframe *)rc_queue_head(&stream->music_queue);
    pthread_mutex_unlock(&stream->music_lock);
    if (music == NULL)
        return -1;

    if (music != NULL && stream->process[OUT_MUSIC_RSMPL_PROC_ID] == NULL) {
        if (karaok_need_resample(music, cfg->sample_rate,
                            cfg->channels, cfg->format, &in_attr, &out_attr)){
            RC_LOGD("create music resample");
            stream->process[OUT_MUSIC_RSMPL_PROC_ID] = karaok_create_resample(&in_attr, &out_attr);
            if (stream->process[OUT_MUSIC_RSMPL_PROC_ID] != NULL)
                stream->af_count++;
        }
    }

    if (stream->process[OUT_MUSIC_RSMPL_PROC_ID] != NULL) {
        karaok_aframe_resample(stream->process[OUT_MUSIC_RSMPL_PROC_ID], music, &output);
        /** send output to mixer */
        if (output != NULL) {
            ret = karaok_output_mixer_send_frame(stream->process[OUT_MIX_PROC_ID],
                                                 OUTPUT_CHNID_MUSIC, output);
            if (ret != 0) {
                /** add more proc */
                ALOGE("mixer send music frame error");
                rc_aframe_unref(output);
            }

            /** release input if length is 0 */
            if (rc_aframe_get_length(music) == 0) {
                pthread_mutex_lock(&stream->music_lock);
                music = rc_queue_pop(&stream->music_queue);
                pthread_mutex_unlock(&stream->music_lock);
                rc_aframe_unref(music);
                music = NULL;
            }
        }
    } else {
        ret = karaok_output_mixer_send_frame(stream->process[OUT_MIX_PROC_ID],
                                             OUTPUT_CHNID_MUSIC, music);
        /** pop this frame if send success, mixer will release it */
        if (ret == 0) {
            pthread_mutex_lock(&stream->music_lock);
            music = rc_queue_pop(&stream->music_queue);
            pthread_mutex_unlock(&stream->music_lock);
        } else {
            ALOGE("mixer send music frame error");
        }
    }

    return 0;
}

static int karaok_output_get_mic(struct rk_karaok_stream *stream)
{
    int ret = 0;
    struct rc_aframe *mic = NULL;
    struct rc_aframe *output = NULL;
    struct rc_audio_attr in_attr = { 0 };
    struct rc_audio_attr out_attr = { 0 };
    struct rc_aio_sound_attr *cfg = &stream->default_cfg;

__AGAIN:
    pthread_mutex_lock(&stream->mic_lock);
    mic = (struct rc_aframe *)rc_queue_head(&stream->mic_queue);
    pthread_mutex_unlock(&stream->mic_lock);
    if (mic == NULL)
        return -1;

    if (mic != NULL && stream->process[OUT_MIC_RSMPL_PROC_ID] == NULL) {
        if (karaok_need_resample(mic, cfg->sample_rate,
                            cfg->channels, cfg->format, &in_attr, &out_attr)) {
            RC_LOGD("create mic resample");
            stream->process[OUT_MIC_RSMPL_PROC_ID] = karaok_create_resample(&in_attr, &out_attr);
            if (stream->process[OUT_MIC_RSMPL_PROC_ID] != NULL)
                stream->af_count++;
        }
    }

    if (stream->process[OUT_MIC_RSMPL_PROC_ID] != NULL) {
        karaok_aframe_resample(stream->process[OUT_MIC_RSMPL_PROC_ID], mic, &output);
        if (output != NULL) {
            ret = karaok_output_mixer_send_frame(stream->process[OUT_MIX_PROC_ID],
                                                 OUTPUT_CHNID_MIC, output);
            if (ret != 0) {
                /** add more proc */
                ALOGE("mixer send mic frame error");
                rc_aframe_unref(output);
            }
        }

        if (rc_aframe_get_length(mic) == 0) {
            pthread_mutex_lock(&stream->mic_lock);
            mic = rc_queue_pop(&stream->mic_queue);
            pthread_mutex_unlock(&stream->mic_lock);
            rc_aframe_unref(mic);
            mic = NULL;
            if (!rc_queue_empty(&stream->mic_queue))
                goto __AGAIN;
        }
    } else {
        ret = karaok_output_mixer_send_frame(stream->process[OUT_MIX_PROC_ID],
                                             OUTPUT_CHNID_MIC, mic);
        /** pop this frame if send mixer success */
        if (ret == 0) {
            pthread_mutex_lock(&stream->mic_lock);
            mic = rc_queue_pop(&stream->mic_queue);
            pthread_mutex_unlock(&stream->mic_lock);
            if (!rc_queue_empty(&stream->mic_queue))
                goto __AGAIN;
        } else {
            ALOGE("mixer send mic frame error");
        }
    }

    return 0;
}

static int karaok_output_queue_micref(
        struct rk_karaok_stream *stream, struct rc_aframe *output)
{
    int ret = 0;
    struct rc_aframe *ref_output = NULL;

    if (stream->output_lock != NULL) {
        pthread_mutex_lock(stream->output_lock);
        /** clone for mic ref */
        ref_output = rc_aframe_clone(output);
        rc_aframe_set_offset(ref_output, rc_aframe_get_offset(output));
        rc_aframe_set_length(ref_output, rc_aframe_get_length(output));

        ret = rc_queue_push(stream->output_queue, ref_output);
        if (ret != 0) {
            ALOGE("%s: queue mix data to mic ref fail queue size %d",
                    __FUNCTION__, rc_queue_size(stream->output_queue));
            rc_aframe_unref(ref_output);
        }
        pthread_mutex_unlock(stream->output_lock);
    }

    return 0;
}

static int karaok_mix_output(struct rk_karaok_stream *stream)
{
    struct rc_aframe *mix_output = NULL;
    struct rc_aframe *rkstudio_output = NULL;
    struct rc_ao_ctx *ao = NULL;
    int ret = 0;

    if (stream->process[OUT_MIX_PROC_ID] == NULL) {
        stream->process[OUT_MIX_PROC_ID] = karaok_create_mixer(stream);
        if (stream->process[OUT_MIX_PROC_ID] == NULL) {
            ALOGE("%s: create mixer fail", __FUNCTION__);
            return -1;
        }
    }
    if (s_rkstudio_enable && stream->process[OUT_STUDIO_PROC_ID] == NULL) {
        stream->process[OUT_STUDIO_PROC_ID] = karaok_create_rkstudio(stream, RK_STUDIO_CORE_OUTPUT);
        if (stream->process[OUT_STUDIO_PROC_ID] == NULL) {
            ALOGE("%s: create rkstudio fail", __FUNCTION__);
            return -1;
        }
    }
    /** get music frame to mixer */
    karaok_output_get_music(stream);
    /** get mic frame to mixer */
    karaok_output_get_mic(stream);
    /** get a mixer frame to play */
    rc_mpu_af_get_frame(stream->process[OUT_MIX_PROC_ID], 0, &mix_output);
    if (mix_output == NULL) {
        usleep(1000);
        return -1;
    }

    if (s_rkstudio_enable) {
        /** rkstudio process */
        ret = rc_mpu_af_send_frame(stream->process[OUT_STUDIO_PROC_ID], 0, mix_output);
        if (ret != 0) {
            ALOGE("%s: send mix frame to rkstudio fail", __FUNCTION__);
            rc_aframe_unref(mix_output);
            return -1;
        }
        rc_mpu_af_get_frame(stream->process[OUT_STUDIO_PROC_ID], 0, &rkstudio_output);
        if (rkstudio_output == NULL) {
            usleep(1000);
            return -1;
        }
    } else {
        rkstudio_output = mix_output;
    }

    if (s_howling_enable) {
        /** send output data to mic */
        karaok_output_queue_micref(stream, rkstudio_output);
    }

    pthread_mutex_lock(&stream->lock);

    ALOGV("%s: ao send data %p length %d", __FUNCTION__,
            rc_aframe_get_data(rkstudio_output), rc_aframe_get_length(rkstudio_output));

    for (int i = 0; i < RK_KARAOK_OUT_CHN_MAX; i++) {
        ao = (struct rc_ao_ctx *)stream->infos[i].aio_device;
        if (ao)
            rc_mpu_ao_send_frame(ao, rkstudio_output);
    }
    rc_aframe_unref(rkstudio_output);
    rkstudio_output = NULL;
    pthread_mutex_unlock(&stream->lock);

    return 0;
}

static int karaok_push_frame_to_output(
        struct rk_karaok_stream *stream, struct rc_aframe *frame)
{
    int ret = 0;

    if (frame == NULL) {
        ALOGE("%s: null frame", __FUNCTION__);
        return -1;
    }

    if (stream == NULL) {
        ALOGE("%s: null stream", __FUNCTION__);
        rc_aframe_unref(frame);
        return -1;
    }

    pthread_mutex_lock(&stream->lock);
    if (stream->output_lock != NULL) {
        pthread_mutex_lock(stream->output_lock);
        ret = rc_queue_push(stream->output_queue, frame);
        if (ret != 0) {
            ALOGE("%s: queue data to output fail", __FUNCTION__);
            rc_aframe_unref(frame);
        }
        pthread_mutex_unlock(stream->output_lock);
    } else {
        rc_aframe_unref(frame);
    }
    pthread_mutex_unlock(&stream->lock);

    return 0;
}

static int karaok_mic_push_frame_to_output(
    struct rk_karaok_stream *stream, struct rc_aframe *frame)
{
    struct rc_aframe *studio_frm = NULL;
    rc_s32 ret = RC_OK;

    if (s_rkstudio_enable) {
        /** rkstudio process */
        ret = rc_mpu_af_send_frame(stream->process[MIC_STUDIO_PROC_ID], 0, frame);
        if (ret != 0) {
            ALOGE("%s: send frame to rkstduio fail", __FUNCTION__);
            rc_aframe_unref(frame);
            return -1;
        }
        rc_mpu_af_get_frame(stream->process[MIC_STUDIO_PROC_ID], 0, &studio_frm);
        if (studio_frm == NULL)
            return -1;
    } else {
        studio_frm = frame;
    }

    return karaok_push_frame_to_output(stream, studio_frm);
}

static int karaok_mic_thread_callback(struct rk_karaok_stream *stream)
{
    rc_s32 ret = 0;
    struct rc_aframe *mic_frm = NULL;
    struct rc_aframe *ref_frm = NULL;
    struct rc_aframe *mix_frm = NULL;
    struct rc_aframe *howling_frm = NULL;
    struct rc_ai_ctx *ai = (struct rc_ai_ctx *)stream->infos[0].aio_device;

    ret = rc_mpu_ai_get_frame(ai, &mic_frm);
    if (stream->process[MIC_RESAMPLE_PROC_ID] == NULL) {
        /** force 48K 2chn s16 mic data */
        struct rc_audio_attr in_attr = { 0 };
        struct rc_audio_attr out_attr = { 0 };

        if (karaok_need_resample(mic_frm, KARAOK_MIC_PROC_RATE,
                                KARAOK_MIC_PROC_CHANNEL,
                                RC_AUDIO_SAMPLE_FMT_S16, &in_attr, &out_attr)) {
            RC_LOGD("create mic resample");
            stream->process[MIC_RESAMPLE_PROC_ID] = karaok_create_resample(&in_attr, &out_attr);
            if (stream->process[MIC_RESAMPLE_PROC_ID] != NULL)
                stream->af_count++;
        }
    }
    if (stream->process[MIC_RESAMPLE_PROC_ID] != NULL) {
        struct rc_aframe *resample_frm = NULL;

        karaok_aframe_resample(stream->process[MIC_RESAMPLE_PROC_ID], mic_frm, &resample_frm);
        if (resample_frm != NULL) {
            rc_aframe_unref(mic_frm);
            mic_frm = resample_frm;
        }
    }

    if (s_howling_enable) {
        if (ret != 0 || mic_frm == NULL) {
            usleep(10000);
        } else {
            ALOGV("%s: mic_frm %p length %d", __FUNCTION__,
                   mic_frm, rc_aframe_get_length(mic_frm));

            /** send mic and ref data to micref */
            rc_mpu_af_send_frame(stream->process[MIC_MICREF_PROC_ID], 0, mic_frm);
        }

        pthread_mutex_lock(&stream->ref_lock);
        ref_frm = rc_queue_pop(&stream->ref_queue);
        if (ref_frm) {
            ALOGV("%s: ref_frm %p length %d", __FUNCTION__,
                   ref_frm, rc_aframe_get_length(ref_frm));
            rc_mpu_af_send_frame(stream->process[MIC_MICREF_PROC_ID], 1, ref_frm);
        }
        pthread_mutex_unlock(&stream->ref_lock);

        do {
            mix_frm = NULL;
            rc_mpu_af_get_frame(stream->process[MIC_MICREF_PROC_ID], 0, &mix_frm);
            if (mix_frm) {
                ALOGV("%s: mix_frm %p length %d", __FUNCTION__,
                       mix_frm, rc_aframe_get_length(mix_frm));
                do {
                    ret = rc_mpu_af_send_frame(stream->process[MIC_HOWLING_PROC_ID], 0, mix_frm);
                    if (ret == RC_ERR_NOBUF) {
                        usleep(1000);
                        continue;
                    } else {
                        break;
                    }
                } while (1);
                howling_frm = NULL;
                rc_mpu_af_get_frame(stream->process[MIC_HOWLING_PROC_ID], 0, &howling_frm);
                if (howling_frm) {
                    ALOGV("%s: howling_frm %p length %d", __FUNCTION__,
                           howling_frm, rc_aframe_get_length(howling_frm));
                    karaok_mic_push_frame_to_output(stream, howling_frm);
                }
            }
        } while (mix_frm != NULL);
    } else {
        if (ret != 0 || mic_frm == NULL)
            usleep(10000);
        else
            karaok_mic_push_frame_to_output(stream, mic_frm);
    }

    return 0;
}

static int karaok_stream_output_chn_start(
        struct rk_karaok_stream *stream, const struct rk_karaok_attr *attr)
{
    struct rc_aio_chn_attr aio_attr;
    struct rc_ao_ctx *ao = NULL;
    int ret = 0;

    RC_LOGD("%s: chn=%d, card=%d, device=%d", __FUNCTION__,
            attr->output.chn_id, attr->output.card, attr->output.device);

    memset(&aio_attr, 0, sizeof(struct rc_aio_chn_attr));
    aio_attr.output_buf_cnt = 2;
    aio_attr.output_buf_size = stream->default_cfg.period_size * stream->default_cfg.channels
                                    * rc_get_bytes_per_sample(stream->default_cfg.format);
    memcpy(&aio_attr.sound, &stream->infos[attr->output.chn_id].cfg,
           sizeof(struct rc_aio_sound_attr));
    /** create ao to open sound card for output */
    ret = rc_mpu_ao_create_chn(&ao, &aio_attr);
    if (ret != 0 || ao == NULL) {
        RC_LOGD("%s: card = %d, device = %d failed",
                __FUNCTION__, aio_attr.sound.card, aio_attr.sound.device);
        return -1;
    }

    pthread_mutex_lock(&stream->lock);
    stream->infos[attr->output.chn_id].aio_device = (void *)ao;
    pthread_mutex_unlock(&stream->lock);

    return ret;
}

static int karaok_stream_output_chn_stop(
        struct rk_karaok_stream *stream, const struct rk_karaok_attr *attr)
{
    struct rc_ao_ctx *ao = (struct rc_ao_ctx *)stream->infos[attr->output.chn_id].aio_device;

    RC_LOGD("%s: chn_id = %d", __FUNCTION__, attr->output.chn_id);

    pthread_mutex_lock(&stream->lock);
    if (ao != NULL)
        rc_mpu_ao_destroy_chn(ao);

    stream->infos[attr->output.chn_id].aio_device = NULL;

    pthread_mutex_unlock(&stream->lock);

    return 0;
}

static void *karaok_thread_function(void *opaque)
{
    struct rk_karaok_stream *stream = (struct rk_karaok_stream *)opaque;
    enum rk_karaok_strm_type type = stream->type;

    while (!stream->thread_quit) {
        if (type == RK_KARAOK_STREAM_OUTPUT)
            karaok_mix_output(stream);
        else if (type ==  RK_KARAOK_STREAM_MIC)
            karaok_mic_thread_callback(stream);
    }

    RC_LOGD("%s:%d exit.", __FUNCTION__, __LINE__);
    return NULL;
}

static void *karaok_create_effect_vocal_separate(
        int sample_rate, int in_chns, int out_chns, int format, int frames)
{

    int ret = 0;
    struct rc_af_attr attr;
    struct rc_af_ctx *ctx = NULL;

    memset(&attr, 0, sizeof(struct rc_af_attr));
    attr.type = RC_AF_TYPE_VOCAL;
    attr.input_buf_cnt = 1;
    attr.output_buf_cnt = 2;
    attr.output_buf_size = 512*1024;
    attr.vocal.sample_rate = sample_rate;
    attr.vocal.in_chns = in_chns;
    attr.vocal.out_chns = out_chns;
    attr.vocal.fmt = format;
    // npu: 48K, 32ms(1536), cpu:48K,16ms(768)
    attr.vocal.frames = KARAOK_VOCAL_FRAME_SIZE;
    attr.vocal.bypass = 0;
    attr.vocal.vocal_level = 100;
    attr.vocal.guitar_level = 100;
    attr.vocal.drums_level = 100;
    attr.vocal.others_level = 100;

    if (frames == attr.vocal.frames || sample_rate == 48000)
        attr.vocal.bypass = 1;

    ret = rc_mpu_af_create(&ctx, &attr);
    if (ret != RC_OK || ctx == NULL) {
        ALOGE("create type = %d fail", attr.type);
        return NULL;
    }

    return ctx;
}

rc_s32 karaok_stream_create_thread(struct rk_karaok_stream *stream)
{
    struct rc_thread_attr thread_attr;
    struct rc_thread *thread = &stream->thread;
    char *name[RK_KARAOK_STREAM_BUTT] = {
        "karaok_mic",
        "karaok_music",
        "karaok_output",
    };

    RC_LOGD("%s:%d type = %d", __FUNCTION__, __LINE__, stream->type);
    if (thread->thread != NULL)
        return -1;

    if (rc_thread_init(thread,
           karaok_thread_function, stream, name[stream->type])) {
        ALOGE("failed to create thread");
        return -1;
    }

    if (rc_thread_get_attr(thread, &thread_attr)) {
        ALOGE("test thread fail");
        return -1;
    }

    thread_attr.priority = 10;
    thread_attr.sched = RC_SCHED_RR;
    if (rc_thread_set_attr(thread, &thread_attr)) {
        ALOGE("rc_thread_set_attr fail");
        return -1;
    }

    stream->thread_quit = 0;
    RC_LOGD("%s:%d type = %d, sched policy(%d) priority(%d) success",
        __FUNCTION__, __LINE__, stream->type, thread_attr.sched, thread_attr.priority);

    rc_thread_start(thread);

    return 0;
}

rc_s32 karaok_stream_destory_thread(struct rk_karaok_stream *stream)
{
    struct rc_thread *thread = &stream->thread;

    if (thread->thread == NULL)
        return -1;

    stream->thread_quit = 1;
    rc_thread_stop(thread);
    rc_thread_deinit(thread);

    return 0;
}

int karaok_stream_create(int stream_id, KARAOK_STREAM *karaok_stream)
{
    int i = 0;
    struct rk_karaok_stream *stream =
        (struct rk_karaok_stream *)rc_calloc(sizeof(struct rk_karaok_stream));

    if (!s_inited) {
        s_inited = 1;
        rc_env_get_u32("vendor.audio.howling.enable", &s_howling_enable, 0);
        rc_env_get_u32("vendor.audio.rkstudio.enable", &s_rkstudio_enable, 0);
        rc_env_get_u32("vendor.audio.rhythm.enable", &s_rhythm_enable, 0);
        rc_env_get_u32("vendor.audio.force.channels", &s_force_channels, RK_KARAOK_DEFAULT_CHNS);
    }

    for (i = 0; i < KARAOK_MAX_PROC; i++)
        stream->process[i] = NULL;

    stream->type = stream_id;
    stream->af_count = 0;
    stream->thread_quit = 0;
    stream->infrm = NULL;
    stream->thread.thread = NULL;

    rc_queue_init(&stream->mic_queue, 100);
    rc_queue_init(&stream->music_queue, 100);
    rc_queue_init(&stream->ref_queue, 100);

    *karaok_stream = (void *)stream;

    return 0;
}

int karaok_stream_destroy(KARAOK_STREAM karaok_stream)
{
    int i = 0;
    struct rk_karaok_stream *stream = NULL;

    stream = (struct rk_karaok_stream *)karaok_stream;
    if (stream == NULL) {
        ALOGE("%s: stream is NULL", __FUNCTION__);
        return -1;
    }

    pthread_mutex_lock(&stream->lock);

    karaok_stream_destory_thread(stream);
    ALOGE("stream %p type %d quit %d", stream, stream->type, stream->thread_quit);
    if (stream->type == RK_KARAOK_STREAM_MIC) {
        struct rc_ai_ctx *ai = (struct rc_ai_ctx *)stream->infos[0].aio_device;

        if (ai != NULL)
            rc_mpu_ai_destroy_chn(ai);

        stream->infos[0].aio_device = NULL;
    }
    rc_queue_flush(&stream->ref_queue, karaok_release_frame);
    rc_queue_flush(&stream->mic_queue, karaok_release_frame);
    rc_queue_flush(&stream->music_queue, karaok_release_frame);

    for (i = 0; i < KARAOK_MAX_PROC; i++) {
        if (stream->process[i] != NULL) {
            rc_mpu_af_destroy(stream->process[i]);
            stream->process[i] = NULL;
        }
    }
    pthread_mutex_unlock(&stream->lock);

    return 0;
}

int karaok_stream_set_param(
        KARAOK_STREAM karaok_stream, struct rk_karaok_strm_param *param)
{
    struct rk_karaok_card_info *info = NULL;
    struct rk_karaok_stream *stream = NULL;

    stream = (struct rk_karaok_stream *)karaok_stream;
    if (stream == NULL || param == NULL) {
        ALOGE("%s: param is null, stream %p param %p",
                __FUNCTION__, stream, param);
        return -1;
    }

    if (param->cfg.format != PCM_FORMAT_S16_LE) {
        ALOGE("%s:%d format = %d not support",
                __FUNCTION__, __LINE__, param->cfg.format);
        return -1;
    }

    pthread_mutex_lock(&stream->lock);
    info = &stream->infos[param->chn_id];

    memset(info, 0, sizeof(struct rk_karaok_card_info));
    stream->use_thread = param->use_thread;
    info->cfg.card = param->card;
    info->cfg.device = param->device;
    info->cfg.sample_rate = param->cfg.rate;
    info->cfg.channels = param->cfg.channels;
    info->cfg.format = rc_samples_fmt_to_rc(param->cfg.format);
    info->cfg.period_count = param->cfg.period_count;
    info->cfg.period_size = param->cfg.period_size;
    info->cfg.start_threshold = param->cfg.start_threshold;
    info->cfg.stop_threshold = param->cfg.stop_threshold;
    info->cfg.silence_threshold = param->cfg.silence_threshold;
    info->cfg.silence_size = param->cfg.silence_size;
    info->cfg.avail_min = param->cfg.avail_min;
    pthread_mutex_unlock(&stream->lock);

    RC_LOGD("%s: type=%d, cfg=%p, use_thread=%d, card=%d, device=%d",
            __FUNCTION__, stream->type, &info->cfg, stream->use_thread,
            param->card, param->device);
    RC_LOGD("%s: rate=%d, channel=%d, format=%d period_size=%d",
            __FUNCTION__, info->cfg.sample_rate,
            info->cfg.channels, info->cfg.format, info->cfg.period_size);

    return 0;
}

int karaok_stream_start_music(KARAOK_STREAM karaok_stream)
{
    struct rk_karaok_stream *music_strm  = NULL;
    struct rc_aio_sound_attr *attr = NULL;

    music_strm = (struct rk_karaok_stream *)karaok_stream;
    if (music_strm == NULL) {
        ALOGE("%s: stream is NULL", __FUNCTION__);
        return -1;
    }

    attr = &music_strm->infos[0].cfg;
    memcpy(&music_strm->default_cfg, attr, sizeof(struct rc_aio_sound_attr));

    music_strm->process[MUSIC_VOCAL_SEP_PROC_ID]
                                    = karaok_create_effect_vocal_separate(
                                            attr->sample_rate,
                                            2,
                                            attr->channels,
                                            attr->format,
                                            attr->period_size);
    if (music_strm->process[MUSIC_VOCAL_SEP_PROC_ID] == NULL)
        goto __FAILED;

    if (s_rkstudio_enable) {
        music_strm->process[MUSIC_STUDIO_PROC_ID] =
                karaok_create_rkstudio(music_strm, RK_STUDIO_CORE_MUSIC);
        if (music_strm->process[MUSIC_STUDIO_PROC_ID] == NULL)
            goto __FAILED;
    }

    if (s_rhythm_enable) {
        music_strm->process[MUSIC_RHYTHM_PROC_ID] =
                karaok_create_rhythm_detect(music_strm);
        if (music_strm->process[MUSIC_RHYTHM_PROC_ID] == NULL)
            goto __FAILED;
    }

    music_strm->type  = RK_KARAOK_STREAM_MUSIC;
    music_strm->infrm = rc_aframe_create(NULL);

    rc_aframe_set_channels(music_strm->infrm,  attr->channels);
    rc_aframe_set_nb_frames(music_strm->infrm, attr->period_size);

    ALOGD("%s:%d music start success channels=%d frames=%d",
            __FUNCTION__, __LINE__, attr->channels, attr->period_size);

    return 0;
__FAILED:
    RC_LOGD("%s:%d fail", __FUNCTION__, __LINE__);
    return -1;
}

int karaok_stream_start_output(KARAOK_STREAM karaok_stream)
{
    struct rk_karaok_stream *output_strm = NULL;

    output_strm = (struct rk_karaok_stream *)karaok_stream;
    if (output_strm == NULL) {
        ALOGE("%s: stream is NULL", __FUNCTION__);
        return -1;
    }

    output_strm->type = RK_KARAOK_STREAM_OUTPUT;

    /** set default config */
    output_strm->default_cfg.sample_rate = RK_KARAOK_DEFAULT_RATE;
    output_strm->default_cfg.channels = s_force_channels;
    output_strm->default_cfg.format = RC_AUDIO_SAMPLE_FMT_S16;
    output_strm->default_cfg.period_size = RK_KARAOK_PERIOD_SIZE;
    output_strm->default_cfg.period_count = 2;

    if (output_strm->use_thread) {
        /** create a thread to write datas */
        karaok_stream_create_thread(output_strm);
    }

    RC_LOGD("%s:%d success %p", __FUNCTION__, __LINE__, output_strm);
    return 0;
}

int karaok_stream_start_mic(KARAOK_STREAM karaok_stream)
{
    int ret = 0;
    struct rk_karaok_stream *mic_strm = NULL;
    struct rc_ai_ctx *ai = NULL;
    struct rc_aio_sound_attr *cfg = NULL;
    struct rc_aio_chn_attr attr;

    mic_strm = (struct rk_karaok_stream *)karaok_stream;
    if (mic_strm == NULL) {
        ALOGE("%s: stream is NULL", __FUNCTION__);
        return -1;
    }

    cfg = &mic_strm->infos[0].cfg;
    memcpy(&mic_strm->default_cfg, cfg, sizeof(struct rc_aio_sound_attr));

    memset(&attr, 0, sizeof(struct rc_aio_chn_attr));
    attr.output_buf_cnt = 10;
    attr.output_buf_size = cfg->period_size * cfg->channels * rc_get_bytes_per_sample(cfg->format);
    memcpy(&attr.sound, cfg, sizeof(struct rc_aio_sound_attr));

    mic_strm->type = RK_KARAOK_STREAM_MIC;
    RC_LOGD("%s: card=%d, device=%d", __FUNCTION__, attr.sound.card, attr.sound.device);
    RC_LOGD("%s: output_buf_size=%d, frames=%d, channels=%d, sample=%d",
            __FUNCTION__, attr.output_buf_size, cfg->period_size,
            cfg->channels, rc_get_bytes_per_sample(cfg->format));

    /** create ao to open sound card for output */
    ret = rc_mpu_ai_create_chn(&ai, &attr);
    if (ret != 0 || ai == NULL) {
        RC_LOGD("%s: card = %d, device = %d fail",
                __FUNCTION__, attr.sound.card, attr.sound.device);
        return -1;
    }

    /** create howling process for mic stream */
    {
        mic_strm->process[MIC_MICREF_PROC_ID] = karaok_create_micref(mic_strm);
        if (mic_strm->process[MIC_MICREF_PROC_ID] != NULL)
            mic_strm->af_count++;
        mic_strm->process[MIC_HOWLING_PROC_ID] = karaok_create_howling(mic_strm);
        if (mic_strm->process[MIC_HOWLING_PROC_ID] != NULL)
            mic_strm->af_count++;
    }
    /** create studio process for mic stream */
    if (s_rkstudio_enable) {
        mic_strm->process[MIC_STUDIO_PROC_ID] =
                    karaok_create_rkstudio(mic_strm, RK_STUDIO_CORE_MIC);
        if (mic_strm->process[MIC_STUDIO_PROC_ID] != NULL)
            mic_strm->af_count++;
    }

    mic_strm->infos[0].aio_device = (void *)ai;
    /** create a thread to write datas */
    if (mic_strm->use_thread)
        karaok_stream_create_thread(mic_strm);

    RC_LOGD("%s:%d success %p", __FUNCTION__, __LINE__, mic_strm);

    return 0;
}

int karaok_stream_send_music(KARAOK_STREAM karaok_stream, char *inbuf, int size)
{
    int ret = 0;
    int send_vs_again = 0;
    int send_studio_again = 0;
    int vs_retry = 10;
    int studio_retry = 10;
    rc_u64 pts = rc_time_get_relative_us();
    struct rc_aframe *infrm = NULL;
    struct rc_aframe *outfrm = NULL;
    struct rc_aframe *rkstudio_frm = NULL;
    struct rc_aframe *rhythm_frm = NULL;
    struct rk_karaok_stream *music_strm = NULL;
    struct rc_aio_sound_attr *attr = NULL;

    music_strm = (struct rk_karaok_stream *)karaok_stream;
    if (music_strm == NULL) {
        ALOGE("%s: stream is NULL", __FUNCTION__);
        return -1;
    }

    attr = &music_strm->infos[0].cfg;

    /** for avoid to copy datas */
    infrm = music_strm->infrm;
    rc_aframe_set_data(infrm, inbuf);
    rc_aframe_set_length(infrm, size);
    rc_aframe_set_offset(infrm, 0);
    rc_aframe_set_sample_rate(infrm, attr->sample_rate);
    rc_aframe_set_sample_fmt(infrm,  attr->format);
    rc_aframe_set_channels(infrm,    attr->channels);
    rc_aframe_set_nb_frames(infrm,   attr->period_size);

    /** get current time for pts */
    pts = rc_time_get_relative_us();
    rc_aframe_set_pts(infrm, pts);

    ALOGV("%s: data: %p, size: %d", __FUNCTION__,
            rc_aframe_get_data(infrm), rc_aframe_get_length(infrm));

#if KARAOK_RECORD_MUSIC
    if (music_strm->record_music_fp == NULL) {
        char file_name[128];

        snprintf(file_name, sizeof(file_name), "/data/music_%d.pcm", attr->sample_rate);
        music_strm->record_music_fp = fopen(file_name, "wb");
    }
    if (music_strm->record_music_fp != NULL) {
        fwrite(rc_aframe_get_data(infrm), 1,
               rc_aframe_get_length(infrm), music_strm->record_music_fp);
        fflush(music_strm->record_music_fp);
    }
#endif
    /** for music rhythm detect */
    if (s_rhythm_enable) {
        struct rc_aframe *clone = rc_aframe_clone(infrm);
        rc_aframe_set_offset(clone, rc_aframe_get_offset(infrm));
        rc_aframe_set_length(clone, rc_aframe_get_length(infrm));
        ret = rc_mpu_af_send_frame(music_strm->process[MUSIC_RHYTHM_PROC_ID], 0, clone);
        if (ret != 0) {
            rc_aframe_unref(clone);
        }
        rc_mpu_af_get_frame(music_strm->process[MUSIC_RHYTHM_PROC_ID], 0, &rhythm_frm);
        if (rhythm_frm != NULL) {
            rc_mpu_af_release_frame(music_strm->process[MUSIC_RHYTHM_PROC_ID], 0, rhythm_frm);
        }
    };

__RETRY_SEND_VS:
    ret = rc_mpu_af_send_frame(music_strm->process[MUSIC_VOCAL_SEP_PROC_ID], 0, infrm);
    if (ret != 0)
        send_vs_again = 1;
    else
        send_vs_again = 0;

    ret = rc_mpu_af_get_frame(music_strm->process[MUSIC_VOCAL_SEP_PROC_ID], 0, &outfrm);
    if (outfrm != NULL) {
__RETRY_SEND_STDIO:
        if (s_rkstudio_enable) {
            /** rkstudio process */
            ret = rc_mpu_af_send_frame(music_strm->process[MUSIC_STUDIO_PROC_ID], 0, outfrm);
            if (ret != 0)
                send_studio_again = 1;
            else
                send_studio_again = 0;

            rc_mpu_af_get_frame(music_strm->process[MUSIC_STUDIO_PROC_ID], 0, &rkstudio_frm);
            if (ret == 0 && rkstudio_frm != NULL) {
                /** add this music frame to output stream */
                karaok_push_frame_to_output(music_strm, rkstudio_frm);
                rkstudio_frm = NULL;
            }
            if (send_studio_again == 1) {
                if (studio_retry > 0) {
                    usleep(10000);
                    studio_retry--;
                    goto __RETRY_SEND_STDIO;
                } else {
                    ALOGE("%s:%d drop music frame", __FUNCTION__, __LINE__);
                }
            }
        } else {
            karaok_push_frame_to_output(music_strm, outfrm);
            outfrm = NULL;
        }
    }
    if (send_vs_again == 1) {
        if (vs_retry > 0) {
            usleep(10000);
            vs_retry--;
            goto __RETRY_SEND_VS;
        } else {
            ALOGE("%s:%d drop music frame", __FUNCTION__, __LINE__);
        }
    }

    rc_aframe_set_data(infrm, NULL);
    rc_aframe_set_length(infrm, 0);

    return 0;
}

int karaok_stream_bind_music(KARAOK_STREAM music, KARAOK_STREAM output)
{
    struct rk_karaok_stream *music_strm = NULL;
    struct rk_karaok_stream *out_strm = NULL;

    music_strm = (struct rk_karaok_stream *)music;
    out_strm = (struct rk_karaok_stream *)output;
    if (music_strm == NULL) {
        ALOGE("%s: stream is NULL", __FUNCTION__);
        return -1;
    }

    if (out_strm != NULL) {
        pthread_mutex_lock(&music_strm->lock);
        music_strm->output_queue = &out_strm->music_queue;
        music_strm->output_lock = &out_strm->music_lock;
        pthread_mutex_unlock(&music_strm->lock);
    }

    return 0;
}

int karaok_stream_unbind_music(KARAOK_STREAM music, KARAOK_STREAM output)
{
    struct rk_karaok_stream *music_strm = NULL;
    struct rk_karaok_stream *out_strm = NULL;

    music_strm = (struct rk_karaok_stream *)music;
    out_strm = (struct rk_karaok_stream *)output;
    if (music_strm == NULL) {
        ALOGE("%s: stream is NULL", __FUNCTION__);
        return -1;
    }

    pthread_mutex_lock(&music_strm->lock);
    music_strm->output_queue = NULL;
    music_strm->output_lock = NULL;
    pthread_mutex_unlock(&music_strm->lock);

    return 0;
}

int karaok_stream_bind_mic(KARAOK_STREAM mic, KARAOK_STREAM output)
{
    struct rk_karaok_stream *mic_strm = NULL;
    struct rk_karaok_stream *out_strm = NULL;

    mic_strm = (struct rk_karaok_stream *)mic;
    out_strm = (struct rk_karaok_stream *)output;
    if (mic_strm == NULL) {
        ALOGE("%s: stream is NULL", __FUNCTION__);
        return -1;
    }

    if (out_strm != NULL) {
        pthread_mutex_lock(&mic_strm->lock);
        mic_strm->output_queue = &out_strm->mic_queue;
        mic_strm->output_lock = &out_strm->mic_lock;
        pthread_mutex_unlock(&mic_strm->lock);

        pthread_mutex_lock(&out_strm->lock);
        out_strm->output_queue = &mic_strm->ref_queue;
        out_strm->output_lock = &mic_strm->ref_lock;
        pthread_mutex_unlock(&out_strm->lock);
    }

    return 0;
}

int karaok_stream_unbind_mic(KARAOK_STREAM mic, KARAOK_STREAM output)
{
    struct rk_karaok_stream *mic_strm = NULL;
    struct rk_karaok_stream *out_strm = NULL;

    mic_strm = (struct rk_karaok_stream *)mic;
    out_strm = (struct rk_karaok_stream *)output;
    if (mic_strm == NULL) {
        ALOGE("%s: stream is NULL", __FUNCTION__);
        return -1;
    }

    pthread_mutex_lock(&mic_strm->lock);
    mic_strm->output_queue = NULL;
    mic_strm->output_lock = NULL;
    pthread_mutex_unlock(&mic_strm->lock);

    if (out_strm != NULL) {
        pthread_mutex_lock(&out_strm->lock);
        out_strm->output_queue = NULL;
        out_strm->output_lock = NULL;
        pthread_mutex_unlock(&out_strm->lock);
    }

    return 0;
}

int karaok_stream_set_attr(
        KARAOK_STREAM karaok_stream, const struct rk_karaok_attr *attr)
{
    struct rk_karaok_stream *stream = NULL;
    int ret = 0;

    stream = (struct rk_karaok_stream *)karaok_stream;
    if (stream == NULL) {
        ALOGE("%s: stream is NULL", __FUNCTION__);
        return -1;
    }

    switch (attr->cmd) {
    case RK_KARAOK_CMD_MUSIC: {
        struct rc_audio_vocal_separate_attr vocal_attr;

        rc_mpu_af_contorl(stream->process[MUSIC_VOCAL_SEP_PROC_ID],
                          RC_AF_CMD_VOCAL_GET_ATTR, &vocal_attr);
        vocal_attr.vocal_level = attr->music.volume.vocal_percent;
        vocal_attr.guitar_level = attr->music.volume.guitar_percent;
        vocal_attr.drums_level = attr->music.volume.drums_percent;
        vocal_attr.others_level = attr->music.volume.other_percent;
        rc_mpu_af_contorl(stream->process[MUSIC_VOCAL_SEP_PROC_ID],
                          RC_AF_CMD_VOCAL_SET_ATTR, &vocal_attr);
    } break;
    case RK_KARAOK_CMD_OUTPUT: {
        if (attr->output.enable)
            ret = karaok_stream_output_chn_start(stream, attr);
        else
            ret = karaok_stream_output_chn_stop(stream, attr);
    } break;
    case RK_KARAOK_CMD_STUDIO_CB: {
        struct rc_audio_rkstudio_param st_param;

        if (!s_rkstudio_enable)
            break;

        memset(&st_param, 0, sizeof(struct rc_audio_rkstudio_param));
        st_param.core_id = attr->studio_cb.core_id;
        st_param.msg_id = attr->studio_cb.msg_id;
        st_param.data = attr->studio_cb.data;
        st_param.len = attr->studio_cb.length;
        ret = rc_mpu_af_contorl(stream->process[STUDIO_PROC_ID],
                                RC_AF_CMD_STUDIO_CB_PARAM, &st_param);
    } break;
    default:
        break;
    }

    return ret;
}

int karaok_stream_get_attr(KARAOK_STREAM karaok_stream, struct rk_karaok_attr *attr)
{
    struct rk_karaok_stream *stream = NULL;
    int ret = 0;

    stream = (struct rk_karaok_stream *)karaok_stream;
    if (stream == NULL) {
        ALOGE("%s: stream is NULL", __FUNCTION__);
        return -1;
    }

    switch (attr->cmd) {
    case RK_KARAOK_CMD_MUSIC_RHYTHM: {
        struct rc_audio_rhythm_result rhythm_result;

        if (!s_rhythm_enable)
            break;

        ret = rc_mpu_af_contorl(stream->process[MUSIC_RHYTHM_PROC_ID],
                                RC_AF_CMD_RHYTHM_QUERY_RESULT, &rhythm_result);
        if (ret == 0) {
            attr->music.rhythm.index = rhythm_result.index;
            attr->music.rhythm.drum_state = rhythm_result.drum_state;
            attr->music.rhythm.level_detect_band_cnt = rhythm_result.level_detect_band_cnt;
            attr->music.rhythm.level_detect_freq = rhythm_result.level_detect_freq;
            attr->music.rhythm.level_detect_power = rhythm_result.level_detect_power;
            attr->music.rhythm.envelope_detect_band_cnt = rhythm_result.envelope_detect_band_cnt;
            attr->music.rhythm.envelope_detect_freq = rhythm_result.envelope_detect_freq;
            attr->music.rhythm.envelope_detect_track_cnt = rhythm_result.envelope_detect_track_cnt;
            attr->music.rhythm.envelope_detect_track = rhythm_result.envelope_detect_track;
        }
    } break;
    default:
        break;
    }

    return 0;
}
