// SPDX-License-Identifier: GPL-2.0
/*
 * debug system definition header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __OSAL_INCLUDE_RC_LOG_DEF_H__
#define __OSAL_INCLUDE_RC_LOG_DEF_H__

#define RC_LOG_ENV_TAG          "rc_log_level"

#define RC_LOG_ID_MASK          0xFFFFFFF8
#define RC_LOG_LEVEL_MASK       0x7
#define RC_LOG_LEVEL_BITS       3
#define RC_LOG_ID_BITS          29

/*
 * when rc_log_level & RC_LOG_ID_MASK == 0, means set all
 * module to the level.
 */
#define RC_LOG_PRINT_ALL        0

// set env "rc_log_level" to (1 << LOG_ID + RC_LOG_LEVEL_BITS)
enum rc_log_id {
    RC_LOG_ID_FRAMEWORK = 0x0,  // 0x8

    RC_LOG_ID_BUTT,
};

#endif  // __OSAL_INCLUDE_RC_LOG_DEF_H__
