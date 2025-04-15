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
#include "rc_rkaudio_howling.h"

struct rc_mpu_howling_ctx {
    struct rc_rkaudio_howling_ctx howling;
};

static int rc_mpu_howling_init(struct rc_af_ctx *ctx)
{
    struct rc_mpu_howling_ctx *mpu_howling = ctx->mpu->priv_data;
    struct rc_audio_howling_attr *attr = &ctx->attr.howling;

    return rc_rkaudio_howling_init(&mpu_howling->howling, attr);
}

static int rc_mpu_howling_deinit(struct rc_af_ctx *ctx)
{
    struct rc_mpu_howling_ctx *mpu_howling = ctx->mpu->priv_data;

    return rc_rkaudio_howling_deinit(&mpu_howling->howling);
}

static int rc_mpu_howling_process(
        struct rc_af_ctx *ctx, struct rc_aframe *in_frm, struct rc_aframe *out_frm)
{
    struct rc_mpu_howling_ctx *mpu_howling = ctx->mpu->priv_data;

    return rc_rkaudio_howling_process(&mpu_howling->howling, in_frm, out_frm);
}

static int rc_mpu_howling_control(struct rc_af_ctx *ctx, rc_s32 cmd, void *args)
{
    (void)ctx;
    (void)cmd;
    (void)args;

    return 0;
}

struct rc_af_api howling_api = {
    .init    = rc_mpu_howling_init,
    .deinit  = rc_mpu_howling_deinit,
    .process = rc_mpu_howling_process,
    .control = rc_mpu_howling_control,
};

struct rc_mpu_stub mpu_af_howling = {
    .name           = "howling",
    .type           = RC_MPU_TYPE_AF,
    .id             = RC_AF_TYPE_HOWLING,
    .priv_data_size = sizeof(struct rc_mpu_howling_ctx),
    .api            = &howling_api,
    .init_static    = NULL,
};
