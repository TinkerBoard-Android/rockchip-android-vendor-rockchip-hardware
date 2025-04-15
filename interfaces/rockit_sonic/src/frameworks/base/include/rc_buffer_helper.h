// SPDX-License-Identifier: GPL-2.0
/*
 * Base buffer helper function header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __BASE_INCLUDE_RC_BUFFER_HELPER_H__
#define __BASE_INCLUDE_RC_BUFFER_HELPER_H__

#include "rc_buffer.h"
#include "rc_buffer_pool.h"

struct rc_buffer *rc_buffer_helper_create_buffer(enum rc_buffer_type type,
                                                 struct rc_memory *mem);
rc_s32 rc_buffer_helper_release_frame(struct rc_buffer *buf);

struct rc_buffer_pool *rc_buffer_helper_new_pool(enum rc_buffer_type type,
                                                 rc_s32 max_count);

#endif  // __BASE_INCLUDE_RC_BUFFER_HELPER_H__
