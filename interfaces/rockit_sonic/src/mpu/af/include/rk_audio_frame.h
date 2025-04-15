/*
 * Copyright (C) 2025 Rockchip Electronics Co., Ltd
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
#ifndef _INCLUDE_RK_AUDIO_AFRAME_H__
#define _INCLUDE_RK_AUDIO_AFRAME_H__

#ifdef __cplusplus
extern "C" {
#endif /** __cplusplus */

struct rk_buffer {
    char *data;
    int size;
    int length;
    int offset;
    int flags;
};

struct rk_aframe {
    struct rk_buffer buf;
    int channels;
    int bit_width;
    int sample_fmt;
    int sample_rate;
    int nb_frames;
};

#define rk_accessor_helper(otype, type, field)                                \
    static inline type rk_##otype##_get_##field(const struct rk_##otype *o)   \
    { return (o)->field; }                                                    \
    static inline void rk_##otype##_set_##field(struct rk_##otype *o, type v) \
    { (o)->field = v; }

#define rk_buf_accessor_helper(otype, type, field)                            \
    static inline type rk_##otype##_get_##field(const struct rk_##otype *o)   \
    { return rk_buffer_get_##field(&(o)->buf); }                              \
    static inline void rk_##otype##_set_##field(struct rk_##otype *o, type v) \
    { rk_buffer_set_##field(&(o)->buf, v); }

#define rk_buf_accessors_helper(otype)                  \
    rk_buf_accessor_helper(otype, char *, data)         \
    rk_buf_accessor_helper(otype, int, size)            \
    rk_buf_accessor_helper(otype, int, length)          \
    rk_buf_accessor_helper(otype, int, offset)


rk_buf_accessor_helper(buffer, int, size)
rk_buf_accessor_helper(buffer, int, length)
rk_buf_accessor_helper(buffer, int, offset)

rk_buf_accessors_helper(aframe)

rk_accessor_helper(aframe, int, channels)
rk_accessor_helper(aframe, int, bit_width)
rk_accessor_helper(aframe, int, sample_fmt)
rk_accessor_helper(aframe, int, sample_rate)
rk_accessor_helper(aframe, int, nb_frames)

#ifdef __cplusplus
}
#endif /** End of #ifdef __cplusplus */

#endif  // _INCLUDE_RK_AUDIO_AFRAME_H__
