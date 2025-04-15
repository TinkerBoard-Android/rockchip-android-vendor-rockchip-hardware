// SPDX-License-Identifier: GPL-2.0
/*
 * Automatically generate a list of enabled mpus
 *
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd
 */
#include "rc_mpu.h"
#include "rc_mpu_list.h"

/** generate mpu lists */
static struct rc_mpu_stub *g_mpu_list[] = {
    &mpu_af_vocal_separete,
    &mpu_ai_tinyalsa,
    &mpu_ao_tinyalsa,
    &mpu_af_resample,
    &mpu_af_mixer,
    &mpu_af_howling,
    &mpu_af_micref,
    &mpu_af_eqdrc,
    &mpu_af_rkstudio,
    &mpu_af_rhythm
};

struct rc_mpu_stub *rc_mpu_find(enum rc_mpu_type type, rc_s32 id)
{
    struct rc_mpu_stub *stub = NULL;
    rc_s32 i = 0;

    for (i = 0 ; i <= sizeof(g_mpu_list)/sizeof(struct rc_mpu_stub *); i++) {
        stub = g_mpu_list[i];
        if (type == stub->type && id == stub->id)
            return stub;
    }

    return NULL;
}
