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
#include "rc_rkstudio_impl.h"

struct rc_mpu_rkstudio_ctx {
    struct rc_rkstudio_ctx *rkstudio;
};

static rc_s32 rc_mpu_rkstudio_init(struct rc_af_ctx *ctx)
{
    struct rc_mpu_rkstudio_ctx *mpu_rkstudio = ctx->mpu->priv_data;
    struct rc_audio_rkstudio_attr *attr = &ctx->attr.rkstudio;
    rc_s32 ret;

    ret = rc_rkstudio_impl_create(&mpu_rkstudio->rkstudio);
    if (ret != RC_OK)
        return ret;

    return rc_rkstudio_impl_init(mpu_rkstudio->rkstudio, attr);
}

static rc_s32 rc_mpu_rkstudio_deinit(struct rc_af_ctx *ctx)
{
    struct rc_mpu_rkstudio_ctx *mpu_rkstudio = ctx->mpu->priv_data;

    return rc_rkstudio_impl_destroy(&mpu_rkstudio->rkstudio);
}

static rc_s32 rc_mpu_rkstudio_process(
        struct rc_af_ctx *ctx, struct rc_aframe *in_frm, struct rc_aframe *out_frm)
{
    struct rc_mpu_rkstudio_ctx *mpu_rkstudio = ctx->mpu->priv_data;

    return rc_rkstudio_impl_process(mpu_rkstudio->rkstudio, in_frm, out_frm);
}

static rc_s32 rc_mpu_rkstudio_control(struct rc_af_ctx *ctx, rc_s32 cmd, void *args)
{
    struct rc_mpu_rkstudio_ctx *mpu_rkstudio = ctx->mpu->priv_data;

    switch (cmd) {
    case RC_AF_CMD_STUDIO_CB_PARAM: {
        struct rc_audio_rkstudio_param *param = args;

        return rc_rkstudio_impl_set_cb_param(mpu_rkstudio->rkstudio, param);
    } break;
    default:
        break;  // do nothing for other cmds, just return su
    }

    return 0;
}

struct rc_af_api rkstudio_api = {
    .init    = rc_mpu_rkstudio_init,
    .deinit  = rc_mpu_rkstudio_deinit,
    .process = rc_mpu_rkstudio_process,
    .control = rc_mpu_rkstudio_control,
};

struct rc_mpu_stub mpu_af_rkstudio = {
    .name           = "rkstudio",
    .type           = RC_MPU_TYPE_AF,
    .id             = RC_AF_TYPE_RKSTUDIO,
    .priv_data_size = sizeof(struct rc_mpu_rkstudio_ctx),
    .api            = &rkstudio_api,
    .init_static    = NULL,
};
