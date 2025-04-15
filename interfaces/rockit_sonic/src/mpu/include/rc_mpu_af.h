// SPDX-License-Identifier: GPL-2.0
/*
 * Audio filter processor unit header
 *
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd
 */
#ifndef __MPU_INCLUDE_RC_MPU_AF_H__
#define __MPU_INCLUDE_RC_MPU_AF_H__

#include "rc_type.h"
#include "rc_mpu.h"
#include "rc_comm_af.h"
#include "rc_af_cmd.h"
#include "rc_audio_frame.h"
#include "rc_buffer_pool.h"

#define rc_af_get_api(mpu)  ((struct rc_af_api *)(mpu->stub->api))
typedef rc_s32 rc_af_chn;

struct rc_af_ctx {
    struct rc_mpu *mpu;
    struct rc_af_attr attr;
    struct rc_buffer_pool *pool;
    struct rc_aframe *out_frm;
};

struct rc_af_api {
    rc_s32 (*init)(struct rc_af_ctx *ctx);
    rc_s32 (*deinit)(struct rc_af_ctx *ctx);
    rc_s32 (*process)(struct rc_af_ctx *ctx, struct rc_aframe *in_frm,
                      struct rc_aframe *out_frm);

    rc_s32 (*send_frame)(struct rc_af_ctx *ctx, rc_af_chn in_chn, struct rc_aframe *frm);
    rc_s32 (*get_frame)(struct rc_af_ctx *ctx, rc_af_chn out_chn, struct rc_aframe **frm);

    rc_s32 (*control)(struct rc_af_ctx *ctx, rc_s32 cmd, void *args);
};

rc_s32 rc_mpu_af_create(struct rc_af_ctx **ctx, struct rc_af_attr *attr);
rc_s32 rc_mpu_af_destroy(struct rc_af_ctx *ctx);
rc_s32 rc_mpu_af_send_frame(struct rc_af_ctx *ctx, rc_af_chn in_chn, struct rc_aframe *frm);
rc_s32 rc_mpu_af_get_frame(struct rc_af_ctx *ctx, rc_af_chn out_chn, struct rc_aframe **frm);
rc_s32 rc_mpu_af_release_frame(struct rc_af_ctx *ctx, rc_af_chn out_chn, struct rc_aframe *frm);
rc_s32 rc_mpu_af_contorl(struct rc_af_ctx *ctx, rc_s32 cmd, void *args);

#endif  // __MPU_INCLUDE_RC_MPU_AF_H__
