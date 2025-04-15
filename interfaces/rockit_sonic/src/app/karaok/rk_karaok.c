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
 * hh@rock-chips.com
 */

#define LOG_TAG "rk_karaok"

#include <sys/resource.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include <pthread.h>

#include "rc_malloc.h"
#include "rc_time.h"
#include "rc_log.h"
#include "rc_audio_frame.h"
#include "rc_env.h"

#include "rk_karaok.h"
#include "rk_karaok_strm.h"
#include "rk_studio_server.h"

enum rk_karaok_strm_flags {
    RK_KARAOK_FLAGS_NONE    = 0,
    RK_KARAOK_FLAGS_MIC     = (1 << 0),
    RK_KARAOK_FLAGS_MUSIC   = (1 << 1),
    RK_KARAOK_FLAGS_OUTPUT  = (1 << 2),
    RK_KARAOK_FLAGS_MASK    = 0xf,
};

struct rk_karaok_ctx {
    KARAOK_STREAM stream[RK_KARAOK_STREAM_BUTT];
};

static pthread_mutex_t s_karaok_lock;
static rc_u32 s_force_channels = 0;
static struct rk_karaok_ctx *s_karaok_handle = NULL;

static int karaok_core_ipc_cb(rc_u32 dst_id, rc_u32 msg_id, void *data, rc_u32 len)
{
    int ret = -1;
    rc_u32 core_id = dst_id - 3;
    struct rk_karaok_attr attr;

    if(data == NULL)
        return -1;

    RC_LOGD("%s, core_id %d, msg_id %d data %p len %d",
                __func__,  core_id, msg_id, data, len);

    memset(&attr, 0, sizeof(attr));
    attr.cmd = RK_KARAOK_CMD_STUDIO_CB;
    attr.studio_cb.core_id = core_id;
    attr.studio_cb.msg_id = msg_id;
    attr.studio_cb.data = data;
    attr.studio_cb.length = len;

    switch (core_id) {
    case RK_STUDIO_CORE_MUSIC:
        ret = rk_karaok_stream_set_attr(RK_KARAOK_STREAM_MUSIC, &attr);
        break;
    case RK_STUDIO_CORE_MIC:
        ret = rk_karaok_stream_set_attr(RK_KARAOK_STREAM_MIC, &attr);
        break;
    case RK_STUDIO_CORE_OUTPUT:
        ret = rk_karaok_stream_set_attr(RK_KARAOK_STREAM_OUTPUT, &attr);
        break;
    default:
        break;
    }

    return 0;
}

int karaok_get_ready(void)
{
    int ret = 0;

    pthread_mutex_lock(&s_karaok_lock);

    if (s_karaok_handle != NULL) {
        pthread_mutex_unlock(&s_karaok_lock);
        return 0;
    }

    rc_env_get_u32("vendor.audio.force.channels", &s_force_channels, RK_KARAOK_DEFAULT_CHNS);

    s_karaok_handle = (struct rk_karaok_ctx *)rc_calloc(sizeof(struct rk_karaok_ctx));
    if (s_karaok_handle == NULL) {
        ret = -1;
        goto __FAILED;
    }

    /** start music stream default */
    if (s_karaok_handle->stream[RK_KARAOK_STREAM_MUSIC] == NULL) {
        struct rk_karaok_strm_param music_params;

        ret = karaok_stream_create(RK_KARAOK_STREAM_MUSIC,
                                   &s_karaok_handle->stream[RK_KARAOK_STREAM_MUSIC]);
        if (ret != 0) {
            RC_LOGE("%s init stream failed, ret %d", __FUNCTION__, ret);
            goto __FAILED;
        }
        memset(&music_params, 0, sizeof(struct rk_karaok_strm_param));
        music_params.enable = 1;
        music_params.cfg.rate = RK_KARAOK_DEFAULT_RATE;
        music_params.cfg.channels = s_force_channels;
        music_params.cfg.format = PCM_FORMAT_S16_LE;
        music_params.cfg.period_size = KARAOK_VOCAL_FRAME_SIZE;
        music_params.cfg.period_count = 2;
        ret = karaok_stream_set_param(
                s_karaok_handle->stream[RK_KARAOK_STREAM_MUSIC], &music_params);
        if (ret != 0) {
            RC_LOGE("%s set stream param failed, ret %d", __FUNCTION__, ret);
            goto __FAILED;
        }

        ret = karaok_stream_start_music(s_karaok_handle->stream[RK_KARAOK_STREAM_MUSIC]);
        if (ret != 0) {
            RC_LOGE("%s start music stream failed, ret %d", __FUNCTION__, ret);
            goto __FAILED;
        }
    }

    if (s_karaok_handle->stream[RK_KARAOK_STREAM_OUTPUT] == NULL) {
        struct rk_karaok_strm_param output_params;

        ret = karaok_stream_create(RK_KARAOK_STREAM_OUTPUT,
                                   &s_karaok_handle->stream[RK_KARAOK_STREAM_OUTPUT]);
        if (ret != 0) {
            RC_LOGE("%s init stream failed, ret %d", __FUNCTION__, ret);
            goto __FAILED;
        }
        memset(&output_params, 0, sizeof(struct rk_karaok_strm_param));
        output_params.enable = 1;
        output_params.use_thread = 1;
        output_params.cfg.rate = RK_KARAOK_DEFAULT_RATE;
        output_params.cfg.channels = s_force_channels;
        output_params.cfg.format = PCM_FORMAT_S16_LE;
        output_params.cfg.period_size = RK_KARAOK_PERIOD_SIZE;
        output_params.cfg.period_count = 2;
        ret = karaok_stream_set_param(
                s_karaok_handle->stream[RK_KARAOK_STREAM_OUTPUT], &output_params);
        if (ret != 0) {
            RC_LOGE("%s set stream param failed, ret %d", __FUNCTION__, ret);
            goto __FAILED;
        }

        ret = karaok_stream_start_output(s_karaok_handle->stream[RK_KARAOK_STREAM_OUTPUT]);
        if (ret != 0) {
            RC_LOGE("%s start music stream failed, ret %d", __FUNCTION__, ret);
            goto __FAILED;
        }
    }

    karaok_stream_bind_music(s_karaok_handle->stream[RK_KARAOK_STREAM_MUSIC],
                             s_karaok_handle->stream[RK_KARAOK_STREAM_OUTPUT]);

    rc_rkstudio_tun_init(karaok_core_ipc_cb);

    pthread_mutex_unlock(&s_karaok_lock);

    return 0;
__FAILED:
    pthread_mutex_unlock(&s_karaok_lock);

    return ret;
}

int rk_karaok_stream_start(
        int strm_id,
        struct rk_karaok_strm_param *param)
{
    int ret = 0;

    if (karaok_get_ready()) {
        RC_LOGE("%s: karaok get ready failed", __FUNCTION__);
        return -1;
    }

    pthread_mutex_lock(&s_karaok_lock);

    if (!param || strm_id < 0 || strm_id >= RK_KARAOK_STREAM_BUTT) {
        RC_LOGE("%s: invail parameters. param %p strm_id %d",
                __FUNCTION__, param, strm_id);
        return -1;
    }

    switch (strm_id) {
    case RK_KARAOK_STREAM_MIC: {
        if (s_karaok_handle->stream[strm_id] == NULL) {
            ret = karaok_stream_create(strm_id, &s_karaok_handle->stream[strm_id]);
            if (ret != 0) {
                RC_LOGE("%s init stream failed, ret %d", __FUNCTION__, ret);
                goto __FAILED;
            }
        }
        ret = karaok_stream_set_param(s_karaok_handle->stream[strm_id], param);
        if (ret != 0) {
            RC_LOGE("%s set stream param failed, ret %d", __FUNCTION__, ret);
            goto __FAILED;
        }
        ret = karaok_stream_start_mic(s_karaok_handle->stream[strm_id]);
        if (ret != 0) {
            RC_LOGE("%s start output stream failed, ret %d", __FUNCTION__, ret);
            goto __FAILED;
        }
        ret = karaok_stream_bind_mic(s_karaok_handle->stream[RK_KARAOK_STREAM_MIC],
                                     s_karaok_handle->stream[RK_KARAOK_STREAM_OUTPUT]);
        if (ret != 0) {
            RC_LOGE("%s update mic stream failed, ret %d", __FUNCTION__, ret);
            goto __FAILED;
        }
    } break;
    case RK_KARAOK_STREAM_OUTPUT: {
        #if 0
        if (param->chn_id != RK_KARAOK_OUT_CHN_SPEAKER) {
            RC_LOGD("%s: only use speaker stream id %d", __FUNCTION__, strm_id);
            break;
        }
        #endif
        struct rk_karaok_attr output_attr;

        ret = karaok_stream_set_param(s_karaok_handle->stream[strm_id], param);
        if (ret != 0) {
            RC_LOGE("%s set stream param failed, ret %d", __FUNCTION__, ret);
            goto __FAILED;
        }

        memset(&output_attr, 0, sizeof(output_attr));
        output_attr.cmd = RK_KARAOK_CMD_OUTPUT;
        output_attr.output.chn_id = param->chn_id;
        output_attr.output.enable = 1;
        output_attr.output.device = param->device;
        output_attr.output.card = param->card;
        ret = karaok_stream_set_attr(s_karaok_handle->stream[strm_id], &output_attr);
        if (ret != 0) {
            RC_LOGE("%s set output attr failed, ret %d", __FUNCTION__, ret);
            goto __FAILED;
        }
    } break;
    default:
        RC_LOGE("%s: unknown stream id %d", __FUNCTION__, strm_id);
        return -1;
    }

    pthread_mutex_unlock(&s_karaok_lock);

    return 0;
__FAILED:
    karaok_stream_destroy(s_karaok_handle->stream[strm_id]);
    s_karaok_handle->stream[strm_id] = NULL;
    pthread_mutex_unlock(&s_karaok_lock);

    return ret;
}

int rk_karaok_stream_stop(int strm_id, int chn_id)
{
    int ret = 0;

    if (strm_id < 0 || strm_id >= RK_KARAOK_STREAM_BUTT
        || chn_id < 0 || chn_id >= RK_KARAOK_OUT_CHN_MAX) {
        RC_LOGE("%s: invail parameters. strm_id %d chn_id %d",
              __FUNCTION__, strm_id, chn_id);
        return -1;
    }

    if (karaok_get_ready()) {
        RC_LOGE("%s: karaok get ready failed", __FUNCTION__);
        return -1;
    }

    pthread_mutex_lock(&s_karaok_lock);
    switch (strm_id) {
    case RK_KARAOK_STREAM_MIC: {
        karaok_stream_unbind_mic(s_karaok_handle->stream[RK_KARAOK_STREAM_MIC],
                                    s_karaok_handle->stream[RK_KARAOK_STREAM_OUTPUT]);
        ret = karaok_stream_destroy(s_karaok_handle->stream[RK_KARAOK_STREAM_MIC]);
        s_karaok_handle->stream[RK_KARAOK_STREAM_MIC] = NULL;
    } break;
    case RK_KARAOK_STREAM_OUTPUT: {
        struct rk_karaok_attr output_attr;

        memset(&output_attr, 0, sizeof(output_attr));
        output_attr.cmd = RK_KARAOK_CMD_OUTPUT;
        output_attr.output.chn_id = chn_id;
        output_attr.output.enable = 0;
        ret = karaok_stream_set_attr(s_karaok_handle->stream[strm_id], &output_attr);
        if (ret != 0) {
            RC_LOGE("%s set output attr failed, ret %d", __FUNCTION__, ret);
            return ret;
        }
    } break;
    default:
        RC_LOGE("%s: unknown stream id %d", __FUNCTION__, strm_id);
        return -1;
    }

    pthread_mutex_unlock(&s_karaok_lock);

    return ret;
}

int rk_karaok_send_music(char *inbuf, int size)
{
    int ret = 0;

    if (karaok_get_ready()) {
        RC_LOGE("%s: karaok get ready failed", __FUNCTION__);
        return -1;
    }

    pthread_mutex_lock(&s_karaok_lock);

    ret = karaok_stream_send_music(
            s_karaok_handle->stream[RK_KARAOK_STREAM_MUSIC], inbuf, size);

    pthread_mutex_unlock(&s_karaok_lock);

    return ret;
}

int rk_karaok_stream_set_attr(int strm_id, const struct rk_karaok_attr *attr)
{
    int ret = 0;

    if (karaok_get_ready()) {
        RC_LOGE("%s: karaok get ready failed", __FUNCTION__);
        return -1;
    }

    pthread_mutex_lock(&s_karaok_lock);

    ret = karaok_stream_set_attr(s_karaok_handle->stream[strm_id], attr);

    pthread_mutex_unlock(&s_karaok_lock);

    return ret;
}

int rk_karaok_stream_get_attr(int strm_id, struct rk_karaok_attr *attr)
{
    int ret = 0;

    if (karaok_get_ready()) {
        RC_LOGE("%s: karaok get ready failed", __FUNCTION__);
        return -1;
    }

    pthread_mutex_lock(&s_karaok_lock);

    ret = karaok_stream_get_attr(s_karaok_handle->stream[strm_id], attr);

    pthread_mutex_unlock(&s_karaok_lock);

    return ret;
}
