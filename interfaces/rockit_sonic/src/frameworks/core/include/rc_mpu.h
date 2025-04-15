// SPDX-License-Identifier: GPL-2.0
/*
 * MPU(Media Process Unit) header
 *
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd
 */
#ifndef __CORE_INCLUDE_RK_MPU_H__
#define __CORE_INCLUDE_RK_MPU_H__

#include "rc_type.h"
#include "rc_list.h"

#define RC_MPU_MAX_EXT_IDS        16
#define RC_MPU_CAP_ALL_IDS        (1 << 0)
#define RC_MPU_CAP_BUTT           (1 << 8)
#define RC_MPU_CAP_CUSTOM(n)      (RC_MPU_CAP_BUTT << (n))
#define rc_mpu_has_cap(mpu, flag) \
    ((mpu)->stub->capabilities & (flag))


enum rc_mpu_type {
    RC_MPU_TYPE_AF,
    RC_MPU_TYPE_AI,
    RC_MPU_TYPE_AO,
    RC_MPU_TYPE_BUTT
};

struct rc_mpu;
struct rc_mpu_stub {
    /** The name of mpu */
    const char *name;
    /** The type of mpu */
    enum rc_mpu_type type;
    /** Unique ID of the same mpu type */
    int id;
    /** Maybe mpu support multi id type */
    int ext_ids[RC_MPU_MAX_EXT_IDS];
    int ext_id_cnt;
    /** The capability indicators of mpu */
    int capabilities;

    /** The size of private data for the mpu */
    int priv_data_size;
   // struct rc_list_head list;
    /**
     * The api definition of mpu, different mpus can define their
     * own interfaces.
     */
    void *api;
    /** Initialize mpu static data */
    void (*init_static)(void);
};

struct rc_mpu {
    /** The mpu's descriptor information */
    const struct rc_mpu_stub *stub;
    /** The mpu's private data */
    void *priv_data;
};

int rc_mpu_create(struct rc_mpu **mpu, enum rc_mpu_type type, rc_s32 id);
void rc_mpu_destroy(struct rc_mpu *mpu);

#endif  // __CORE_INCLUDE_RK_MPU_H__
