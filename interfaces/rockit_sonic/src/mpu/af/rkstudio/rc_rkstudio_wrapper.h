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
#ifndef __RKSTUDIO_RC_RKSTUDIO_WRAPPER_H_
#define __RKSTUDIO_RC_RKSTUDIO_WRAPPER_H_

#include "rc_type.h"

#include "rkstudio_common.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif /** __cplusplus */
#endif /** __cplusplus */

rc_s32 rc_rkstudio_fade_win_init(FadeWinCoeff *coeff, rc_s32 nWinLen);
rc_s32 rc_rkstudio_fade_win_destroy(FadeWinCoeff *coeff);

BlockPro *rc_rkstudio_graph_init(
        rc_s32 rate, rc_s32 bits, rc_s32 nBlockSize,
        FadeWinCoeff *coeff, rc_u32 toolVersion);
rc_s32 rc_rkstudio_graph_destroy(BlockPro *graph);

rc_s32 rc_rkstudio_algo_register(RkStudioFunc *func);
rc_s32 rc_rkstudio_algo_get_size(BlockAlgo *algo);

BlockAlgo *rc_rkstudio_init_own(BlockPro *graph, rc_s32 inPin, rc_s32 outPin,
                                rc_s32 algoType, void *param, rc_s32 paramSize);
rc_s32 rc_rkstudio_destroy_own(BlockAlgo *algo);

rc_s32 rc_rkstudio_init(BlockAlgo *algo);
rc_s32 rc_rkstudio_destroy(BlockAlgo *algo);
rc_s32 rc_rkstudio_set(BlockAlgo *algo, void *param, rc_u32 offset, rc_u32 size);
rc_s32 rc_rkstudio_get(BlockAlgo *algo, void *param, rc_u32 offset, rc_u32 *size);
rc_s32 rc_rkstudio_process(BlockAlgo *algo, rc_float **in, rc_float **out);

rc_s32 rc_rkstudio_deinterlace(
        rc_u8 *in, rc_float **out, rc_s32 chn, rc_s32 nBlockSize, rc_s32 bits);
rc_s32 rc_rkstudio_interlace(
        rc_float **in, rc_u8 *out, rc_s32 chn, rc_s32 nBlockSize, rc_s32 bits);

#ifdef __cplusplus
#if __cplusplus
}
#endif /** __cplusplus */
#endif /** __cplusplus */

#endif // __RKSTUDIO_RC_RKSTUDIO_WRAPPER_H_
