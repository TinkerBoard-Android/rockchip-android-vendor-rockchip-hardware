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
#ifndef __RHYTHM_DETECT_RC_RHYTHM_DETECT_H_
#define __RHYTHM_DETECT_RC_RHYTHM_DETECT_H_

#include <stdio.h>

#include "rc_type.h"
#include "rc_queue.h"
#include "rc_thread.h"
#include "rc_sem.h"
#include "rc_mutex.h"
#include "rc_audio_frame.h"
#include "rc_buffer_pool.h"
#include "rc_comm_af.h"
#include "rc_rhythm_wrapper.h"

struct rc_rhythm_config {
    rc_s32 sample_rate;
    rc_s32 channels;
    rc_s32 bits;
    rc_s32 frames;
    rc_s32 frame_size;
    char   uri[512];
    enum rc_audio_sample_fmt format;
};

struct rc_rhythm_ctx {
    void *rhythm_ctx;

    RKrhythmParam     *param;
    RKDrumParam       *drum_param;
    RKLDetectParam    *level_param;
    rc_float          *level_freq;
    rc_float          *level_power;
    RKEnvDetectParam  *env_param;
    rc_float          *env_freq;
    rc_float          *env_track;
    rc_u32             size;

    struct rc_audio_rhythm_result result;
    struct rc_rhythm_config   config;
    struct rc_queue           frm_queue;
    rc_s32                    detect_thd_quit;
    struct rc_thread          detect_thd;
    struct rc_sem             sem;
    struct rc_buffer_pool_cfg pcfg;
    struct rc_buffer_pool    *pool;
    struct rc_aframe         *buffer;
    struct rc_mutex           lock;
    rc_u32                    invoked;
};

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif /** __cplusplus */
#endif /** __cplusplus */

rc_s32 rc_rhythm_impl_create(struct rc_audio_rhythm_attr *attr, struct rc_rhythm_ctx **rhythm_ctx);
rc_s32 rc_rhythm_impl_destroy(struct rc_rhythm_ctx **rhythm_ctx);
rc_s32 rc_rhythm_impl_process(
    struct rc_rhythm_ctx *ctx, struct rc_aframe *src_frm, struct rc_aframe *dst_frm);
rc_s32 rc_rhythm_impl_control(
    struct rc_rhythm_ctx *ctx, rc_s32 cmd, void *args);

#ifdef __cplusplus
#if __cplusplus
}
#endif /** __cplusplus */
#endif /** __cplusplus */

#endif // __RHYTHM_DETECT_RC_RHYTHM_DETECT_H_
