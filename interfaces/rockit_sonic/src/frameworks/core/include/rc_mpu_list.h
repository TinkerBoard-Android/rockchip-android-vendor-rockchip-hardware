// SPDX-License-Identifier: GPL-2.0
/*
 * Automatically generate a list of enabled mpus
 *
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd
 */
#ifndef __CORE_INCLUDE_RC_MPU_LIST_H__
#define __CORE_INCLUDE_RC_MPU_LIST_H__

#include "rc_type.h"
#include "rc_mpu.h"

extern struct rc_mpu_stub mpu_af_vocal_separete;
extern struct rc_mpu_stub mpu_ai_tinyalsa;
extern struct rc_mpu_stub mpu_ao_tinyalsa;
extern struct rc_mpu_stub mpu_af_resample;
extern struct rc_mpu_stub mpu_af_mixer;
extern struct rc_mpu_stub mpu_af_howling;
extern struct rc_mpu_stub mpu_af_micref;
extern struct rc_mpu_stub mpu_af_eqdrc;
extern struct rc_mpu_stub mpu_af_rkstudio;
extern struct rc_mpu_stub mpu_af_rhythm;

struct rc_mpu_stub *rc_mpu_find(enum rc_mpu_type type, rc_s32 id);

#endif  // __CORE_INCLUDE_RC_MPU_LIST_H__
