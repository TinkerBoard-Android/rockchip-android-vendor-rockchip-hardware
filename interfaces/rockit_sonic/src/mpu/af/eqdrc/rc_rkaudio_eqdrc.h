/*
 * Copyright 2025 Rockchip Electronics Co. LTD
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 */
#ifndef __EQDRC_RC_RKAUDIO_EQDRC_H__
#define __EQDRC_RC_RKAUDIO_EQDRC_H__

#include "rc_type.h"
#include "rc_audio_frame.h"

void *rc_eqdrc_create(rc_s32 format, rc_s32 frames);
rc_s32 rc_eqdrc_destrory(void *eqdrc_ctx);
rc_s32 rc_eqdrc_process(void *eqdrc_ctx, struct rc_aframe *in_frm, struct rc_aframe *out_frm);

#endif  // __EQDRC_RC_RKAUDIO_EQDRC_H__
