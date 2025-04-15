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
 */
#ifndef __RHYTHM_DETECT_RC_RHYTHM_WRAPPER_H_
#define __RHYTHM_DETECT_RC_RHYTHM_WRAPPER_H_

#include "rc_type.h"

#include "rkaudio_rhythm_interface.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif /** __cplusplus */
#endif /** __cplusplus */

void* rc_rkaudio_rhythm_init(int rate, int bits, int src_chan, void *param);
void  rc_rkaudio_rhythm_destory(void* st_ptr);
int   rc_rkaudio_rhythm_short(void *st_ptr, short *in, short *out, int in_size);
void  rc_rkaudio_rhythm_param_printf(void *param);
short rc_rkaudio_rhythm_state_invoke(void *st_ptr, Rtythm type);
float* rc_rkaudio_rhythm_address_invoke(void *st_ptr, Rtythm type);

#ifdef __cplusplus
#if __cplusplus
}
#endif /** __cplusplus */
#endif /** __cplusplus */

#endif // __RHYTHM_DETECT_RC_RHYTHM_WRAPPER_H_
