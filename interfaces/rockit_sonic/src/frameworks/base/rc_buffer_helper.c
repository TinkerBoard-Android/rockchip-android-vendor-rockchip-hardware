// SPDX-License-Identifier: GPL-2.0
/*
 * Base buffer helper implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#define LOG_ID   RC_LOG_ID_FRAMEWORK
#define LOG_TAG  "rc_buffer_helper"

#include <string.h>
#include "rc_log.h"
#include "rc_errno.h"
#include "rc_buffer_helper.h"
#include "rc_audio_frame.h"

struct rc_buffer *rc_buffer_helper_create_buffer(enum rc_buffer_type type,
                                                 struct rc_memory *mem)
{
    struct rc_buffer *buf = NULL;

    switch (type) {
    case RC_BUFFER_TYPE_BASE:
        buf = rc_buffer_create(mem);
        break;
    case RC_BUFFER_TYPE_AFRAME:
        buf = rc_to_buffer(rc_aframe_create(mem));
        break;
    default:
        break;
    }

    return buf;
}

rc_s32 rc_buffer_helper_release_frame(struct rc_buffer *buf)
{
    if (rc_buffer_get_type(buf) == RC_BUFFER_TYPE_AFRAME) {
        rc_aframe_unref(rc_buffer_to_aframe(buf));
    } else {
        RC_LOGE("Unknown frame buffer type %d", rc_buffer_get_type(buf));
        return RC_ERR_NOT_PERM;
    }

    return RC_OK;
}

struct rc_buffer_pool *rc_buffer_helper_new_pool(enum rc_buffer_type type,
                                                 rc_s32 max_count)
{
    struct rc_buffer_pool_cfg cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.type = type;
    cfg.max_count = max_count;

    return rc_buffer_pool_create(&cfg);
}
