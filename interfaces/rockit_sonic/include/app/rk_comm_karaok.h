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
#ifndef __APP_RK_COMM_KALAOK_H_
#define __APP_RK_COMM_KALAOK_H_

#include "tinyalsa/asoundlib.h"

#define RK_KARAOK_PERIOD_SIZE   96
#define RK_KARAOK_DEFAULT_CHNS  2
#define RK_KARAOK_DEFAULT_RATE  48000

enum rk_karaok_strm_type {
    RK_KARAOK_STREAM_MIC    = 0,
    RK_KARAOK_STREAM_MUSIC  = 1,
    RK_KARAOK_STREAM_OUTPUT = 2,
    RK_KARAOK_STREAM_BUTT,
};

enum rk_karaok_out_chn {
    RK_KARAOK_OUT_CHN_UNKNOWN = -1,
    RK_KARAOK_OUT_CHN_SPEAKER = 0,
    RK_KARAOK_OUT_CHN_HDMI,
    RK_KARAOK_OUT_CHN_HDMI_1,
    RK_KARAOK_OUT_CHN_SPDIF,
    RK_KARAOK_OUT_CHN_SPDIF_1,
    RK_KARAOK_OUT_CHN_BT,
    RK_KARAOK_OUT_CHN_HDMI_ARC,
    RK_KARAOK_OUT_CHN_MAX,
};

enum rk_studio_core_id {
    RK_STUDIO_CORE_MUSIC    = 0,
    RK_STUDIO_CORE_MIC      = 1,
    RK_STUDIO_CORE_OUTPUT   = 2,
};

enum rk_karaok_attr_cmd {
    RK_KARAOK_CMD_MIC    = 0,
    RK_KARAOK_CMD_MUSIC  = 1,
    RK_KARAOK_CMD_OUTPUT = 2,
    RK_KARAOK_CMD_STUDIO = 3,
    RK_KARAOK_CMD_STUDIO_CB = 4,
    RK_KARAOK_CMD_MUSIC_RHYTHM = 5,
};

struct rk_karaok_strm_param {
    int enable;
    int chn_id;
    int use_thread;
    int card;
    int device;
    struct pcm_config cfg;
};

struct rk_karaok_volume {
    int vocal_percent;      /** 0 - 100% */
    int guitar_percent;     /** 0 - 100% */
    int drums_percent;      /** 0 - 100% */
    int other_percent;      /** 0 - 100% */
};

struct rk_karaok_rhythm {
    /** update data and increase 1; Range: [0, 255] */
    char     index;
    /** drum 0: no drum 1: drum */
    char     drum_state;
    /** level detect */
    uint16_t level_detect_band_cnt;
    float   *level_detect_freq;
    float   *level_detect_power;
    /** envelope detect */
    uint16_t envelope_detect_band_cnt;
    float   *envelope_detect_freq;
    uint16_t envelope_detect_track_cnt;
    float   *envelope_detect_track;
};

struct rk_karaok_music_attr {
    struct rk_karaok_volume volume;
    struct rk_karaok_rhythm rhythm;
};

struct rk_karaok_output_attr {
    int enable;
    int chn_id;
    int device;
    int card;
};

struct rk_karaok_studio_cb_attr {
    int core_id;
    int msg_id;
    void *data;
    int length;
};

struct rk_karaok_studio_attr {
    int    core_id;
    int    addr;
    float *data;
    int    cnt;
    int    custom_id;
    int    offset;
};

struct rk_karaok_attr {
    int cmd;
    union {
        struct rk_karaok_music_attr music;
        struct rk_karaok_output_attr output;
        // struct rk_karaok_mic_attr mic;
        struct rk_karaok_studio_cb_attr studio_cb;
        struct rk_karaok_studio_attr studio;
    };
};

#endif  // __APP_RK_COMM_KALAOK_H_
