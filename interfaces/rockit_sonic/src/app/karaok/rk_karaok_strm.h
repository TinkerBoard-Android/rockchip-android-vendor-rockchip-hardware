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
 * rimon.xu@rock-chips.com
 */
#ifndef __APP_RK_KALAOK_STRM_H_
#define __APP_RK_KALAOK_STRM_H_

#include "rc_audio_frame.h"
#include "rk_comm_karaok.h"

typedef void *KARAOK_STREAM;

#define KARAOK_MUSIC_PROC_RATE  48000
#define KARAOK_MIC_PROC_RATE    48000
#define KARAOK_MIC_PROC_CHANNEL 2
#define KARAOK_VOCAL_FRAME_SIZE 2048
#define KARAOK_MAX_PROC         5

int karaok_stream_create(int stream_id, KARAOK_STREAM *karaok_stream);
int karaok_stream_destroy(KARAOK_STREAM karaok_stream);
int karaok_stream_set_param(KARAOK_STREAM karaok_stream, struct rk_karaok_strm_param *param);

int karaok_stream_start_music(KARAOK_STREAM karaok_stream);
int karaok_stream_start_output(KARAOK_STREAM karaok_stream);
int karaok_stream_start_mic(KARAOK_STREAM karaok_stream);

int karaok_stream_send_music(KARAOK_STREAM karaok_stream, char *inbuf, int size);

int karaok_stream_bind_music(KARAOK_STREAM music, KARAOK_STREAM output);
int karaok_stream_unbind_music(KARAOK_STREAM music, KARAOK_STREAM output);
int karaok_stream_bind_mic(KARAOK_STREAM mic, KARAOK_STREAM output);
int karaok_stream_unbind_mic(KARAOK_STREAM mic, KARAOK_STREAM output);

int karaok_stream_set_attr(KARAOK_STREAM karaok_stream, const struct rk_karaok_attr *attr);
int karaok_stream_get_attr(KARAOK_STREAM karaok_stream, struct rk_karaok_attr *attr);

#endif  // __APP_RK_KALAOK_STRM_H_
