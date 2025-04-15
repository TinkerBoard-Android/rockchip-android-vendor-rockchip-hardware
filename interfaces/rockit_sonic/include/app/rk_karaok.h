/*
 * Copyright 2023 Rockchip Electronics Co. LTD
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
 * hh@rock-chips.com
 */
#ifndef __APP_RK_KALAOK_H_
#define __APP_RK_KALAOK_H_

#include "rk_comm_karaok.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif /** __cplusplus */
#endif /** __cplusplus */

int rk_karaok_stream_start(int strm_id,
                           struct rk_karaok_strm_param *param);
int rk_karaok_stream_stop(int strm_id, int chn_id);

int rk_karaok_send_music(char *inbuf, int size);

int rk_karaok_stream_set_attr(int strm_id, const struct rk_karaok_attr *attr);
int rk_karaok_stream_get_attr(int strm_id, struct rk_karaok_attr *attr);

#ifdef __cplusplus
#if __cplusplus
}
#endif /** __cplusplus */
#endif /** __cplusplus */

#endif  // __APP_RK_KALAOK_H_
