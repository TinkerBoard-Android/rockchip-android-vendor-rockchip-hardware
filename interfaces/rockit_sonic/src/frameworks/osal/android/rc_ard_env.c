// SPDX-License-Identifier: GPL-2.0
/*
 * Android environment variable implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#include <stdio.h>
#include <stdlib.h>
#include <sys/system_properties.h>
#include "rc_env.h"
//#include "rc_errno.h"

void rc_env_get_u32(const char *name, rc_u32 *value, rc_u32 def_value)
{
    char prop[PROP_VALUE_MAX + 1];
    rc_s32 len = __system_property_get(name, prop);

    if (len > 0) {
        char *endptr;
        rc_s32 base = (prop[0] == '0' && prop[1] == 'x') ? (16) : (10);

        *value = strtoul(prop, &endptr, base);
        if (prop == endptr || *endptr != '\0')
            *value = def_value;
    } else {
        *value = def_value;
    }
}

void rc_env_get_str(const char *name, const char **value, const char *def_value)
{
    static unsigned char env_str[2][PROP_VALUE_MAX + 1];
    static rc_s32 env_idx = 0;
    char *prop = (char *)env_str[env_idx];
    rc_s32 len = __system_property_get(name, prop);

    if (len > 0) {
        *value  = prop;
        env_idx = !env_idx;
    } else {
        *value = def_value;
    }
}

rc_s32 rc_env_set_u32(const char *name, rc_u32 value)
{
    char buf[PROP_VALUE_MAX + 1 + 2];

    snprintf(buf, sizeof(buf), "0x%x", value);
    rc_s32 len = __system_property_set(name, buf);

    return (len) ? (0) : (-1);
}

rc_s32 rc_env_set_str(const char *name, char *value)
{
    rc_s32 len = __system_property_set(name, value);

    return (len) ? (0) : (-1);
}
