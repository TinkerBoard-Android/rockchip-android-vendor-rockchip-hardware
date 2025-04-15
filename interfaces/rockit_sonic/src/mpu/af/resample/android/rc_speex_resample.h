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
#ifndef _RC_AF_SPEEX_REAMPLE_HEAD_
#define _RC_AF_SPEEX_REAMPLE_HEAD_
#include "rc_type.h"
#include "rc_comm_audio.h"
#include "rc_audio_frame.h"
#include <audio_utils/resampler.h>

struct rc_resample_ctx {
    struct resampler_itfe *resampler;
    rc_s32 in_rate;
    rc_s32 out_rate;
};

rc_s32 rc_resample_init(struct rc_resample_ctx *ctx, struct rc_audio_resample_attr *attr);
rc_s32 rc_resample_deinit(struct rc_resample_ctx *ctx);
rc_s32 rc_resample_process(struct rc_resample_ctx *ctx,
                           struct rc_aframe *in_frm, struct rc_aframe *out_frm);

#endif  // _RC_AF_SPEEX_REAMPLE_HEAD_

