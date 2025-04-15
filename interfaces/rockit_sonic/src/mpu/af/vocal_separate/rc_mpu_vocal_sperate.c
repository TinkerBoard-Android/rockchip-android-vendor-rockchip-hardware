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
#include "rc_vocal_separate.h"

struct rc_mpu_vocal_ctx {
    struct rc_vocal_separate_ctx vocal;
};

static int rc_mpu_vocal_separate_init(struct rc_af_ctx *ctx)
{
    struct rc_mpu_vocal_ctx *mpu_vocal = ctx->mpu->priv_data;
    struct rc_audio_vocal_separate_attr *attr = &ctx->attr.vocal;
    rc_s32 ret = RC_OK;

    /** if vocal separate is error, force bypass */
    ret = rc_vocal_separate_init(&mpu_vocal->vocal, attr);
    if (ret != RC_OK) {
        mpu_vocal->vocal.bypass = 1;
    }

    return RC_OK;
}

static int rc_mpu_vocal_separate_deinit(struct rc_af_ctx *ctx)
{
    struct rc_mpu_vocal_ctx *mpu_vocal = ctx->mpu->priv_data;

    return rc_vocal_separate_deinit(&mpu_vocal->vocal);
}

static int rc_mpu_vocal_separate_process(struct rc_af_ctx *ctx,
                                         struct rc_aframe *in_frm, struct rc_aframe *out_frm)
{
    struct rc_mpu_vocal_ctx *mpu_vocal = ctx->mpu->priv_data;

    return rc_vocal_separate_process(&mpu_vocal->vocal, in_frm, out_frm);
}

static int rc_mpu_vocal_separate_control(struct rc_af_ctx *ctx, rc_s32 cmd, void *args)
{
    struct rc_mpu_vocal_ctx *mpu_vocal = ctx->mpu->priv_data;

    return rc_vocal_separate_control(&mpu_vocal->vocal, cmd, args);

}

struct rc_af_api vocal_separete_api = {
    .init    = rc_mpu_vocal_separate_init,
    .deinit  = rc_mpu_vocal_separate_deinit,
    .process = rc_mpu_vocal_separate_process,
    .control = rc_mpu_vocal_separate_control,
};

struct rc_mpu_stub mpu_af_vocal_separete = {
    .name           = "vocal separate",
    .type           = RC_MPU_TYPE_AF,
    .id             = RC_AF_TYPE_VOCAL,
    .priv_data_size = sizeof(struct rc_mpu_vocal_ctx),
    .api            = &vocal_separete_api,
    .init_static    = NULL,
};
