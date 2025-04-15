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
#ifndef _AF_RC_RKSTUDIO_IMPL_H_
#define _AF_RC_RKSTUDIO_IMPL_H_

#include "rc_type.h"
#include "rc_mutex.h"
#include "rc_comm_audio.h"

#include "rc_rkstudio_wrapper.h"

struct rc_rkstudio_param {
    rc_u32    id;
    rc_u32    addr;
    rc_float *data;
    rc_u32    cnt;
    rc_s32    custom_id;
    rc_u32    offset;
};

struct  rc_rkstudio_algo {
    AlgoInfoSt  *algo_info;
    rc_s32       algo_cnt;
    rc_float   **input;
    rc_float   **output;
    rc_s32       in_chn;
    rc_s32       out_chn;
    void        *chan_ptr;
    void        *param_ptr;
    void        *core_ptr;
    rc_s32       bypass;
};

struct rc_rkstudio_ctx {
    struct rc_mutex    lock;
    rc_u32             invoke;
    rc_u32             fade_win_inited;
    rc_u32             tool_version;
    FadeWinCoeff       fade_win_coeff;
    BlockPro          *graph;
    ParamHeadSt        param_st;
    void              *param_buf;
    rc_s32             real_core_id;
    rc_s32             need_core_id;
    rc_s32             format;
    rc_s32             bits;
    rc_s32             sample_rate;
    rc_s32             frames;
    rc_s32             in_size;
    rc_s32             out_size;
    struct rc_aframe  *cache_buf;
    struct  rc_rkstudio_algo algo;
};

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif /** __cplusplus */
#endif /** __cplusplus */

rc_s32 rc_rkstudio_impl_create(struct rc_rkstudio_ctx **ctx);
rc_s32 rc_rkstudio_impl_destroy(struct rc_rkstudio_ctx **ctx);
rc_s32 rc_rkstudio_impl_init(
        struct rc_rkstudio_ctx *ctx, struct rc_audio_rkstudio_attr *attr);
rc_s32 rc_rkstudio_impl_process(
        struct rc_rkstudio_ctx *ctx, struct rc_aframe *src, struct rc_aframe *dst);
rc_s32 rc_rkstudio_impl_set_cb_param(
        struct rc_rkstudio_ctx *ctx, struct rc_audio_rkstudio_param *param);

#ifdef __cplusplus
#if __cplusplus
}
#endif /** __cplusplus */
#endif /** __cplusplus */

#endif // _AF_RC_RKSTUDIO_IMPL_H_
