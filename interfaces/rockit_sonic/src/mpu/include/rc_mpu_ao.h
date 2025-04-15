// SPDX-License-Identifier: GPL-2.0
/*
 * ao media process unit header
 *
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd
 */
#ifndef __MPU_INCLUDE_RC_MPU_AO_H__
#define __MPU_INCLUDE_RC_MPU_AO_H__

#include "rc_type.h"
#include "rc_mpu.h"
#include "rc_comm_ao.h"
#include "rc_audio_frame.h"

#define rc_ao_api_get(mpu) ((struct rc_ao_api *)(mpu->stub->api))

enum rc_ao_id {
    RC_AO_ID_NATIVE = 0,
    RC_AO_ID_ALSA,
    RC_AO_ID_TINYALSA,
    RC_AO_ID_BUTT
};

struct rc_buffer_pool;
struct rc_ao_ctx {
    struct rc_mpu *mpu;
    struct rc_buffer_pool *pool;
    struct rc_aio_chn_attr attr;
};

struct rc_ao_api {
    rc_s32 (*init)(struct rc_ao_ctx *ctx);
    rc_s32 (*deinit)(struct rc_ao_ctx *ctx);
    rc_s32 (*send_frame)(struct rc_ao_ctx *ctx, struct rc_aframe *frm);
};

rc_s32 rc_mpu_ao_create_chn(struct rc_ao_ctx **ctx, struct rc_aio_chn_attr *attr);
rc_s32 rc_mpu_ao_destroy_chn(struct rc_ao_ctx *ctx);
rc_s32 rc_mpu_ao_send_frame(struct rc_ao_ctx *ctx, struct rc_aframe *frm);

#endif  // __MPU_INCLUDE_RC_MPU_AO_H__
