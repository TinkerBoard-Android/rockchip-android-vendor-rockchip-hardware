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
#include "rc_rkaudio_eqdrc.h"
#include "rc_log.h"

struct rc_mpu_eqdrc_ctx {
    void *eqdrc_ctx;
};

static rc_s32 rc_mpu_eqdrc_init(struct rc_af_ctx *ctx)
{
    struct rc_mpu_eqdrc_ctx *mpu_eqdrc = ctx->mpu->priv_data;
    struct rc_audio_eqdrc_attr *attr = &ctx->attr.eqdrc;

    mpu_eqdrc->eqdrc_ctx = rc_eqdrc_create(attr->format, attr->frames);
    if (mpu_eqdrc->eqdrc_ctx == NULL) {
        RC_LOGE("rc_eqdrc_create failed");
        return RC_ENO_NULL_PTR;
    }

    return RC_OK;
}

static int rc_mpu_eqdrc_deinit(struct rc_af_ctx *ctx)
{
    struct rc_mpu_eqdrc_ctx *mpu_eqdrc = ctx->mpu->priv_data;

    return rc_eqdrc_destrory(mpu_eqdrc->eqdrc_ctx);
}

static int rc_mpu_eqdrc_process(
        struct rc_af_ctx *ctx, struct rc_aframe *in_frm, struct rc_aframe *out_frm)
{
    struct rc_mpu_eqdrc_ctx *mpu_eqdrc = ctx->mpu->priv_data;

    return rc_eqdrc_process(mpu_eqdrc->eqdrc_ctx, in_frm, out_frm);
}

static int rc_mpu_eqdrc_control(struct rc_af_ctx *ctx, rc_s32 cmd, void *args)
{
    (void)ctx;
    (void)cmd;
    (void)args;

    return 0;
}

struct rc_af_api eqdrc_api = {
    .init    = rc_mpu_eqdrc_init,
    .deinit  = rc_mpu_eqdrc_deinit,
    .process = rc_mpu_eqdrc_process,
    .control = rc_mpu_eqdrc_control,
};

struct rc_mpu_stub mpu_af_eqdrc = {
    .name           = "eqdrc",
    .type           = RC_MPU_TYPE_AF,
    .id             = RC_AF_TYPE_EQ_DRC,
    .priv_data_size = sizeof(struct rc_mpu_eqdrc_ctx),
    .api            = &eqdrc_api,
    .init_static    = NULL,
};
