// SPDX-License-Identifier: GPL-2.0
/*
 * common audio implementation
 *
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd
 */
#include "rc_audio.h"
#include "rc_log.h"

rc_s32 rc_audio_get_default_layout(rc_s32 channels)
{
    rc_s64 layout = 0;
    rc_s32 i = 0;

    for (i = 0; i < channels; i++)
        layout |= (1 << i);

    return layout;
}
