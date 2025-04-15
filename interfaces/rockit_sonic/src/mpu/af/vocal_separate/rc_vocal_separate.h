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
#ifndef _RC_AF_VOCAL_SPERATE_HEAD_
#define _RC_AF_VOCAL_SPERATE_HEAD_
#include <stdio.h>
#include "rc_type.h"
#include "rc_audio_frame.h"
#include "rc_comm_af.h"
#include "rc_mutex.h"
#include "rkaudio_vocal.h"

struct rc_vocal_separate_func {
    fn_rkaudio_vocal_separate_init init;
    fn_rkaudio_vocal_separate_destroy deinit;
    fn_rkaudio_vocal_separate_process process;
    fn_rkaudio_vocal_bypass_process bypass_process;
    fn_rkaudio_vocal_separate_param_get get_param;
    fn_rkaudio_vocal_separate_param_set set_param;

    fn_rkaudio_model_init model_init;
    fn_rkaudio_model_destroy model_destroy;
};

struct rc_vocal_separate_ctx {
    void *lib_handle;
    void *vocal;
    rc_s32 bypass;
    struct rc_vocal_separate_func func;
    struct rc_audio_vocal_separate_attr attr;

    RKAudioMusicParam param;
    struct rc_mutex lock;

    FILE *record_output_fp;
};

int rc_vocal_separate_init(struct rc_vocal_separate_ctx *ctx,
                           struct rc_audio_vocal_separate_attr *attr);
int rc_vocal_separate_deinit(struct rc_vocal_separate_ctx *ctx);
int rc_vocal_separate_process(struct rc_vocal_separate_ctx *ctx,
                              struct rc_aframe *in_frm, struct rc_aframe *out_frm);
int rc_vocal_separate_control(struct rc_vocal_separate_ctx *ctx, rc_s32 cmd, void *args);

#endif // _RC_AF_VOCAL_SPERATE_HEAD_
