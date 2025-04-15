// SPDX-License-Identifier: GPL-2.0
/*
 * ai media process unit header
 *
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd
 */
#ifndef __MPU_INCLUDE_RC_MPU_AI_H__
#define __MPU_INCLUDE_RC_MPU_AI_H__

#include "rc_type.h"
#include "rc_mpu.h"
#include "rc_comm_ai.h"
#include "rc_audio_frame.h"

#define rc_ai_api_get(mpu) ((struct rc_ai_api *)(mpu->stub->api))

enum rc_ai_id {
    RC_AI_ID_NATIVE = 0,
    RC_AI_ID_ALSA,
    RC_AI_ID_TINYALSA,
    RC_AI_ID_BUTT
};

struct rc_buffer_pool;
struct rc_ai_ctx {
    struct rc_mpu *mpu;
    struct rc_buffer_pool *pool;
    struct rc_aio_chn_attr attr;
    struct rc_aframe *out_frm;
};

struct rc_ai_api {
    rc_s32 (*init)(struct rc_ai_ctx *ctx);
    rc_s32 (*deinit)(struct rc_ai_ctx *ctx);
    rc_s32 (*get_frame)(struct rc_ai_ctx *ctx, struct rc_aframe *frm);
};

rc_s32 rc_mpu_ai_create_chn(struct rc_ai_ctx **ctx, struct rc_aio_chn_attr *attr);
rc_s32 rc_mpu_ai_destroy_chn(struct rc_ai_ctx *ctx);
rc_s32 rc_mpu_ai_get_frame(struct rc_ai_ctx *ctx, struct rc_aframe **frm);
rc_s32 rc_mpu_ai_release_frame(struct rc_ai_ctx *ctx, struct rc_aframe *frm);

#endif  // __MPU_INCLUDE_RC_MPU_AI_H__
