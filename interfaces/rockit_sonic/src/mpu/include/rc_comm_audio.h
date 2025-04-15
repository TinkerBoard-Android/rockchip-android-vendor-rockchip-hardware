// SPDX-License-Identifier: GPL-2.0
/*
 * Common audio header
 *
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd
 */
#ifndef __MPU_INCLUDE_RC_COMM_AUDIO_H__
#define __MPU_INCLUDE_RC_COMM_AUDIO_H__

#include "rc_type.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /** __cplusplus */

enum rc_audio_bit_width {
    RC_AUDIO_BIT_WIDTH_8   = 8,   /** 8bit width */
    RC_AUDIO_BIT_WIDTH_16  = 16,  /** 16bit width */
    RC_AUDIO_BIT_WIDTH_24  = 24,  /** 24bit width */
    RC_AUDIO_BIT_WIDTH_32  = 32,  /** 32bit width */
    RC_AUDIO_BIT_WIDTH_64  = 64,  /** 64bit width */
    RC_AUDIO_BIT_WIDTH_BUTT,
};

/** Audio sample format */
enum rc_audio_sample_fmt {
    RC_AUDIO_SAMPLE_FMT_NONE = -1,
    RC_AUDIO_SAMPLE_FMT_U8,         /** unsigned 8 bits */
    RC_AUDIO_SAMPLE_FMT_S16,        /** signed 16 bits */
    RC_AUDIO_SAMPLE_FMT_S32,        /** signed 32 bits */
    RC_AUDIO_SAMPLE_FMT_FLT,        /** float */
    RC_AUDIO_SAMPLE_FMT_DBL,        /** double */

    RC_AUDIO_SAMPLE_FMT_U8P,        /** unsigned 8 bits, planar */
    RC_AUDIO_SAMPLE_FMT_S16P,       /** signed 16 bits, planar */
    RC_AUDIO_SAMPLE_FMT_S32P,       /** signed 32 bits, planar */
    RC_AUDIO_SAMPLE_FMT_FLTP,       /** float, planar */
    RC_AUDIO_SAMPLE_FMT_DBLP,       /** double, planar */
    RC_AUDIO_SAMPLE_FMT_S64,        /** signed 64 bits */
    RC_AUDIO_SAMPLE_FMT_S64P,       /** signed 64 bits, planar */

    RC_AUDIO_SAMPLE_FMT_S24,        /** 24 bits, 3/4 bytes see bit_width  */
    RC_AUDIO_SAMPLE_FMT_S24P,       /** 24 bits, planar, 3/4bytes see bit_width */

    RC_AUDIO_SAMPLE_FMT_NONPCM,     /** Non-PCM data */
    RC_AUDIO_SAMPLE_FMT_NB          /** Number of sample formats */
};

struct rc_aio_sound_attr {
    rc_s32 card;
    rc_s32 device;
    rc_s32 channels;
    rc_s32 sample_rate;
    enum rc_audio_sample_fmt format;
    rc_u32 period_count;
    rc_u32 period_size;

    rc_s32 start_threshold;
    rc_s32 stop_threshold;
    rc_s32 silence_threshold;
    rc_s32 silence_size;
    rc_s32 avail_min;
};

struct rc_aio_chn_attr {
    rc_u32 input_buf_cnt;       /** Max number of input buffer queues */
    rc_u32 output_buf_cnt;      /** The number of output buffers */
    rc_u32 output_buf_size;     /** The Size of output buffer */

    union {
        struct rc_aio_sound_attr sound;
    };
};

struct rc_audio_attr {
    /** Parameters of output */
    rc_s32 sample_rate;
    rc_s32 channels;
    rc_u64 channel_layout;
    enum rc_audio_sample_fmt fmt;
    enum rc_audio_bit_width bit_width;
};

struct rc_audio_vocal_separate_attr {
    rc_s32 sample_rate;
    enum rc_audio_sample_fmt fmt;
    rc_s32 in_chns;
    rc_s32 out_chns;
    rc_s32 frames;
    rc_s32 bypass;          /** for input cache flags */
    rc_s32 vocal_level;     /** 0 - 100% */
    rc_s32 guitar_level;    /** 0 - 100% */
    rc_s32 drums_level;     /** 0 - 100% */
    rc_s32 others_level;    /** 0 - 100% */
    char config[128];
};

struct rc_audio_resample_attr {
    struct rc_audio_attr input;
    struct rc_audio_attr output;
};

struct rc_audio_mixer_attr {
    rc_s32 stream_count;
    rc_s32 frames;        /** how many frame to mixer */
    struct rc_audio_attr input;
};

struct rc_audio_howling_attr {
    rc_s32 sample_rate;
    rc_s32 channels;
    rc_u64 ref_channel_layout;
    rc_u64 rec_channel_layout;
    rc_u64 channel_layout;
    rc_s32 bypass;
    rc_s32 frames;
    rc_s32 pass_through_rec_ref;
    enum rc_audio_sample_fmt fmt;
};

struct rc_audio_micref_attr {
    rc_s32 mix_frames;
    rc_s32 output_chn;  /** mic + ref channels */
    rc_s64 ref_layout;
    rc_s64 rec_layout;
};

struct rc_audio_eqdrc_attr {
    rc_s32 format;
    rc_s32 frames;
};

struct rc_audio_rkstudio_attr {
    rc_s32 core_id;
    rc_s32 format;
    rc_s32 frames;
    rc_s32 sample_rate;
    char   uri[512];
};

struct rc_audio_rkstudio_param {
    rc_s32 core_id;
    rc_s32 msg_id;
    void *data;
    rc_u32 len;
};

struct rc_audio_rhythm_attr {
    rc_s32 sample_rate;
    rc_s32 channels;
    rc_s32 frames;
    char   uri[512];
    enum rc_audio_sample_fmt format;
};

struct rc_audio_rhythm_result {
    /** update data and increase 1; Range: [0, 255] */
    rc_u8     index;
    /** drum 0: no drum 1: drum */
    rc_u8     drum_state;
    /** level detect */
    rc_u16    level_detect_band_cnt;
    rc_float *level_detect_freq;
    rc_float *level_detect_power;
    /** envelope detect */
    rc_u16    envelope_detect_band_cnt;
    rc_float *envelope_detect_freq;
    rc_u16    envelope_detect_track_cnt;
    rc_float *envelope_detect_track;
};

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /** End of #ifdef __cplusplus */

#endif  // __MPU_INCLUDE_RC_COMM_AUDIO_H__
