// SPDX-License-Identifier: GPL-2.0
/*
 * Base audio frame implementation
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#define LOG_ID   RC_LOG_ID_FRAMEWORK
#define LOG_TAG  "rc_aframe"

#include "rc_audio_frame.h"
#include "rc_log.h"
//#include "rc_define.h"
#include "rc_malloc.h"

void rc_aframe_clone_attr(struct rc_aframe *dst, struct rc_aframe *src)
{
    dst->channels = src->channels;
    dst->bit_width = src->bit_width;
    dst->sample_fmt = src->sample_fmt;
    dst->sample_rate = src->sample_rate;
    dst->channel_layout = src->channel_layout;
    dst->pts = src->pts;
    dst->planer_align = src->planer_align;
    dst->nb_frames = src->nb_frames;

    rc_buffer_base_scopy(&dst->buf, &src->buf);
}

static inline void aframe_reset(struct rc_aframe *frm)
{
    /**
     * The following attributes currently do not need
     * to be reset, enable them when needed.
     *
     * frm->channels = 0;
     * frm->bit_width = 0;
     * frm->sample_fmt = 0;
     * frm->sample_rate = 0;
     * frm->channel_layout = 0;
     * frm->pts = RC_NOPTS_VALUE;
     */
    rc_buffer_base_reset(&frm->buf);
    frm->nb_frames = 0;
}

void rc_aframe_release(struct rc_object *obj)
{
    struct rc_aframe *frame = NULL;

    if (!obj)
        return;

    frame = rc_buffer_to_aframe(rc_obj_to_buffer(obj));
    aframe_reset(frame);

    rc_buffer_release(obj);
}

static struct rc_aframe *aframe_create(struct rc_memory *mem,
                                       rc_u32 offset, rc_u32 size)
{
    struct rc_aframe *frm;

    frm = rc_calloc_check(sizeof(*frm), err_ret);
    if (rc_buffer_base_init(&frm->buf, mem, offset, size))
        goto err_buf;

    if (rc_init(&frm->buf, 0, rc_aframe_release))
        goto err_deinit;

    rc_buffer_ref(&frm->buf);
    rc_buffer_set_type(&frm->buf, RC_BUFFER_TYPE_AFRAME);

    return frm;
err_deinit:
    rc_buffer_base_deinit(&frm->buf);
err_buf:
    rc_free(frm);
err_ret:
    RC_LOGE("Failed to create audio frame");
    return NULL;
}

struct rc_aframe *rc_aframe_create_with_blk(struct rc_memory *mem,
                                            rc_u32 offset, rc_u32 size)
{
    if (!mem || offset >= size)
        return NULL;

    return aframe_create(mem, offset, size);
}

struct rc_aframe *rc_aframe_create(struct rc_memory *mem)
{
    return aframe_create(mem, 0, mem ? mem->size : 0);
}

struct rc_aframe *rc_aframe_clone(struct rc_aframe *frm)
{
    struct rc_aframe *cloned_frm;

    if (!frm || !frm->buf.mem)
        return NULL;

    cloned_frm = aframe_create(frm->buf.mem, frm->buf.mem_offset, frm->buf.size);
    if (cloned_frm)
        rc_aframe_clone_attr(cloned_frm, frm);

    return cloned_frm;
}
