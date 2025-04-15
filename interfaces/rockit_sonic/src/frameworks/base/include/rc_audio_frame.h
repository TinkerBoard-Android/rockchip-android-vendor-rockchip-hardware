// SPDX-License-Identifier: GPL-2.0
/*
 * Base audio frame function header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __BASE_INCLUDE_RC_AUDIO_FRAME_H__
#define __BASE_INCLUDE_RC_AUDIO_FRAME_H__

#include "rc_buffer.h"

#define rc_buffer_to_aframe(p)  rc_container_of(p, struct rc_aframe, buf)
#define rc_aframe_to_buffer(p)  (&p->buf)
#define rc_aframe_ref(p)        rc_ref(&p->buf)
#define rc_aframe_unref(p)      rc_unref(&p->buf)
#define rc_aframe_unref_safe(p) \
    { if (p) { rc_unref(&p->buf); (p) = NULL; } }

#define RC_AFRAME_FLAG_EOS      RC_BUFFER_FLAG_EOS

struct rc_aframe {
    struct rc_buffer buf;
    rc_s32 channels;
    rc_s32 bit_width;
    rc_s32 sample_fmt;
    rc_s32 sample_rate;
    rc_u64 channel_layout;
    rc_s64 pts;
    rc_s64 dts;
    rc_s32 duration;
    rc_s32 nb_frames;
    /** align by bytes size */
    rc_s32 planer_align;
};

struct rc_aframe *rc_aframe_create_with_blk(struct rc_memory *mem,
                                            rc_u32 offset, rc_u32 size);
struct rc_aframe *rc_aframe_create(struct rc_memory *mem);
struct rc_aframe *rc_aframe_clone(struct rc_aframe *frm);
void rc_aframe_clone_attr(struct rc_aframe *dst, struct rc_aframe *src);

/**
 * The public properties of the rc_buffer:
 * - rc_aframe_get_fd
 * - rc_aframe_get_phys_addr
 * - rc_aframe_set[get]_data
 * - rc_aframe_set[get]_size
 * - rc_aframe_set[get]_length
 * - rc_aframe_set[get]_offset
 * - rc_aframe_set[get]_index
 * - rc_aframe_set[get]_owner_id
 * - rc_aframe_add[has|clr]_flag
 * - rc_aframe_realloc
 */
rc_buf_accessors_helper(aframe)
/**
 * The properties of the rc_aframe:
 * - rc_aframe_set[get]_channels
 * - rc_aframe_set[get]_bit_width
 * - rc_aframe_set[get]_sample_fmt
 * - rc_aframe_set[get]_sample_rate
 * - rc_aframe_set[get]_channel_layout
 * - rc_aframe_set[get]_pts
 * - rc_aframe_set[get]_nb_frames
 * - rc_aframe_set[get]_planer_align
 */
rc_accessor_helper(aframe, rc_s32, channels)
rc_accessor_helper(aframe, rc_s32, bit_width)
rc_accessor_helper(aframe, rc_s32, sample_fmt)
rc_accessor_helper(aframe, rc_s32, sample_rate)
rc_accessor_helper(aframe, rc_u64, channel_layout)
rc_accessor_helper(aframe, rc_s64, pts)
rc_accessor_helper(aframe, rc_s64, dts)
rc_accessor_helper(aframe, rc_s32, duration)
rc_accessor_helper(aframe, rc_s32, nb_frames)
rc_accessor_helper(aframe, rc_s32, planer_align)

#endif  // __BASE_INCLUDE_RC_AUDIO_FRAME_H__
