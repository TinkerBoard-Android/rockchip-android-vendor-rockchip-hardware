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
#include "rc_mpu.h"
#include "rc_mpu_af.h"
#include "rc_comm_af.h"
#include "rc_rhythm_detect.h"

struct rc_mpu_rhythm_ctx {
    struct rc_rhythm_ctx *rhythm_ctx;
};

static rc_s32 rc_mpu_rhythm_init(struct rc_af_ctx *ctx)
{
    struct rc_mpu_rhythm_ctx *mpu_rhythm = ctx->mpu->priv_data;
    struct rc_audio_rhythm_attr *attr = &ctx->attr.rhythm;

    return rc_rhythm_impl_create(attr, &mpu_rhythm->rhythm_ctx);
}

static rc_s32 rc_mpu_rhythm_deinit(struct rc_af_ctx *ctx)
{
    struct rc_mpu_rhythm_ctx *mpu_rhythm = ctx->mpu->priv_data;

    return rc_rhythm_impl_destroy(&mpu_rhythm->rhythm_ctx);
}

static rc_s32 rc_mpu_rhythm_process(
        struct rc_af_ctx *ctx, struct rc_aframe *in_frm, struct rc_aframe *out_frm)
{
    struct rc_mpu_rhythm_ctx *mpu_rhythm = ctx->mpu->priv_data;

    return rc_rhythm_impl_process(mpu_rhythm->rhythm_ctx, in_frm, out_frm);
}

static rc_s32 rc_mpu_rhythm_control(struct rc_af_ctx *ctx, rc_s32 cmd, void *args)
{
    struct rc_mpu_rhythm_ctx *mpu_rhythm = ctx->mpu->priv_data;

    return rc_rhythm_impl_control(mpu_rhythm->rhythm_ctx, cmd, args);
}

struct rc_af_api rhythm_api = {
    .init    = rc_mpu_rhythm_init,
    .deinit  = rc_mpu_rhythm_deinit,
    .process = rc_mpu_rhythm_process,
    .control = rc_mpu_rhythm_control,
};

struct rc_mpu_stub mpu_af_rhythm = {
    .name           = "rhythm",
    .type           = RC_MPU_TYPE_AF,
    .id             = RC_AF_TYPE_RHYTHM,
    .priv_data_size = sizeof(struct rc_mpu_rhythm_ctx),
    .api            = &rhythm_api,
    .init_static    = NULL,
};
