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
#ifndef _AF_RC_RKAUDIO_HOWLING_H_
#define _AF_RC_RKAUDIO_HOWLING_H_

#include "rkaudio_howling_interface.h"
#include "rc_comm_audio.h"
#include "rc_audio_frame.h"

enum rc_howling_aec_type {
    RC_HOWLING_AEC_REC = 0,
    RC_HOWLING_AEC_REF,
    RC_HOWLING_AEC_MAX
};

enum rc_rec_process_mode {
    RC_HOWLING_REC_PROCESS_NORMAL = 0,
    RC_HOWLING_REC_PROCESS_ALL_SAME,
    RC_HOWLING_REC_PROCESS_ALL_SAME_OUT1,
    RC_HOWLING_REC_PROCESS_MIX,
    RC_HOWLING_REC_PROCESS_MIX_OUT1
};

struct rc_rkaudio_howling_func {
    fn_rkaudio_howling_init init;
    fn_rkaudio_howling_destory destroy;
    fn_rkaudio_howling_short process_short;
    fn_rkaudio_howling_param_printf param_printf;
};

struct rc_rkaudio_howling_ctx {
    void *lib_handle;
    void *rkaudio_ctx;
    struct rc_rkaudio_howling_func func;
    struct rc_audio_howling_attr attr;
    RKHowlingParam howling_params;

    rc_s32 channels[RC_HOWLING_AEC_MAX];
    rc_s64 layout[RC_HOWLING_AEC_MAX];
    rc_bool need_swap;
    rc_s32 rec_process_mode;
    rc_s32 output_channels;
    rc_s32 output_channel_layout;

    FILE *record_in_fp;
    FILE *record_out_fp;
};

rc_s32 rc_rkaudio_howling_init(
        struct rc_rkaudio_howling_ctx *ctx,
        struct rc_audio_howling_attr *attr);
rc_s32 rc_rkaudio_howling_deinit(struct rc_rkaudio_howling_ctx *ctx);
rc_s32 rc_rkaudio_howling_process(
        struct rc_rkaudio_howling_ctx *ctx,
        struct rc_aframe *in_frm,
        struct rc_aframe *out_frm);

#endif // _AF_RC_RKAUDIO_HOWLING_H_
