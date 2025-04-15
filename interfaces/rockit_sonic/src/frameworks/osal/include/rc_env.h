// SPDX-License-Identifier: GPL-2.0
/*
 * OSAL environment variable function header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __OSAL_INCLUDE_RC_ENV_H__
#define __OSAL_INCLUDE_RC_ENV_H__

#include "rc_type.h"

/**
 * @brief Get an unsigned 32-bit integer value from an environment variable
 *
 * @details Retrieves an unsigned 32-bit integer value from the specified environment
 *  variable. If the environment variable does not exist or parsing fails, it uses
 *  the default value.
 *
 * @param name: The name of the environment variable
 * @param value: Pointer to store the retrieved integer value
 * @param[out] def_value: The default value to use if the environment variable does not
 *  exist or parsing fails.
 */
void rc_env_get_u32(const char *name, rc_u32 *value, rc_u32 def_value);

/**
 * @brief Get a string value from an environment variable
 *
 * @param name: The name of the environment variable
 * @param value: Pointer to store the retrieved string
 * @param[out] def_value: The default value to use if the environment variable does not
 *  exist or parsing fails.
 */
void rc_env_get_str(const char *name, const char **value, const char *def_value);

/**
 * @brief Set an unsigned 32-bit integer value as the value of an environment variable
 *
 * @param name: The name of the environment variable
 * @param value: The integer value to be set
 * @return Judge the environment variable value success or failed
 *  - 0: success
 *  - -1: failed
 *  - others: determine by osal
 */
rc_s32 rc_env_set_u32(const char *name, rc_u32 value);

/**
 * @brief Set a string value as the value of an environment variable
 *
 * @param name: The name of the environment variable
 * @param value: The string value to be set
 * @return Judge the environment variable value success or failed
 *  - 0: success
 *  - -1: failed
 *  - others: determine by osal
 */
rc_s32 rc_env_set_str(const char *name, char *value);

#endif  // __OSAL_INCLUDE_RC_ENV_H__
