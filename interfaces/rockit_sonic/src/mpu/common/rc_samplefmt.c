// SPDX-License-Identifier: GPL-2.0
/*
 * Audio sample format related convenience functions
 *
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd
 */
#include <stdio.h>
#include <string.h>
#include "rc_errno.h"
#include "rc_common.h"
#include "rc_malloc.h"
#include "rc_samplefmt.h"

#ifdef CONFIG_OS_ANDROID
#include "tinyalsa/asoundlib.h"
#endif

struct sample_fmt_info {
    char name[8];
    rc_s32 bits;
    rc_s32 planar;
    enum rc_audio_sample_fmt altform; /** planar<->packed alternative form */
};

#ifdef CONFIG_OS_ANDROID
struct sample_fmt_map {
    enum rc_audio_sample_fmt rc_fmt;
    enum pcm_format alsa_fmt;
};

static const struct sample_fmt_map sample_fmt_map[] = {
    {RC_AUDIO_SAMPLE_FMT_U8,  PCM_FORMAT_S8},
    {RC_AUDIO_SAMPLE_FMT_S16, PCM_FORMAT_S16_LE},
    {RC_AUDIO_SAMPLE_FMT_S24, PCM_FORMAT_S24_3LE},
    {RC_AUDIO_SAMPLE_FMT_S32, PCM_FORMAT_S32_LE},
};

rc_s32 rc_samples_fmt_to_rc(rc_s32 alsa_fmt)
{
    rc_s32 i = 0;

    for (i = 0; i < sizeof(sample_fmt_map)/sizeof(struct sample_fmt_map); i++) {
        if (sample_fmt_map[i].alsa_fmt == alsa_fmt)
            return sample_fmt_map[i].rc_fmt;
    }

    return RC_AUDIO_SAMPLE_FMT_NONE;
}

rc_s32 rc_samples_fmt_to_alsa(rc_s32 rc_fmt)
{
    rc_s32 i = 0;

    for (i = 0; i < sizeof(sample_fmt_map)/sizeof(struct sample_fmt_map); i++) {
        if (sample_fmt_map[i].rc_fmt == rc_fmt)
            return sample_fmt_map[i].alsa_fmt;
    }

    return PCM_FORMAT_INVALID;
}
#endif

/** this table gives more information about formats */
static const struct sample_fmt_info sample_fmt_info[RC_AUDIO_SAMPLE_FMT_NB] = {
    [RC_AUDIO_SAMPLE_FMT_U8]   = {.name =   "u8", .bits =  8, .planar = 0,
                                  .altform = RC_AUDIO_SAMPLE_FMT_U8P},
    [RC_AUDIO_SAMPLE_FMT_S16]  = {.name =  "s16", .bits = 16, .planar = 0,
                                  .altform = RC_AUDIO_SAMPLE_FMT_S16P},
    [RC_AUDIO_SAMPLE_FMT_S32]  = {.name =  "s32", .bits = 32, .planar = 0,
                                  .altform = RC_AUDIO_SAMPLE_FMT_S32P},
    [RC_AUDIO_SAMPLE_FMT_S64]  = {.name =  "s64", .bits = 64, .planar = 0,
                                  .altform = RC_AUDIO_SAMPLE_FMT_S64P},
    [RC_AUDIO_SAMPLE_FMT_FLT]  = {.name =  "flt", .bits = 32, .planar = 0,
                                  .altform = RC_AUDIO_SAMPLE_FMT_FLTP},
    [RC_AUDIO_SAMPLE_FMT_DBL]  = {.name =  "dbl", .bits = 64, .planar = 0,
                                  .altform = RC_AUDIO_SAMPLE_FMT_DBLP},
    [RC_AUDIO_SAMPLE_FMT_U8P]  = {.name =  "u8p", .bits =  8, .planar = 1,
                                  .altform = RC_AUDIO_SAMPLE_FMT_U8  },
    [RC_AUDIO_SAMPLE_FMT_S16P] = {.name = "s16p", .bits = 16, .planar = 1,
                                  .altform = RC_AUDIO_SAMPLE_FMT_S16 },
    [RC_AUDIO_SAMPLE_FMT_S32P] = {.name = "s32p", .bits = 32, .planar = 1,
                                  .altform = RC_AUDIO_SAMPLE_FMT_S32 },
    [RC_AUDIO_SAMPLE_FMT_S64P] = {.name = "s64p", .bits = 64, .planar = 1,
                                  .altform = RC_AUDIO_SAMPLE_FMT_S64 },
    [RC_AUDIO_SAMPLE_FMT_FLTP] = {.name = "fltp", .bits = 32, .planar = 1,
                                  .altform = RC_AUDIO_SAMPLE_FMT_FLT },
    [RC_AUDIO_SAMPLE_FMT_DBLP] = {.name = "dblp", .bits = 64, .planar = 1,
                                  .altform = RC_AUDIO_SAMPLE_FMT_DBL },
    [RC_AUDIO_SAMPLE_FMT_NONPCM] = {.name = "npcm", .bits = 0, .planar = 0,
                                  .altform = RC_AUDIO_SAMPLE_FMT_NONPCM },
    [RC_AUDIO_SAMPLE_FMT_S24P]   = {.name =  "s24p", .bits = 0, .planar = 1,
                                  .altform = RC_AUDIO_SAMPLE_FMT_S24},
    [RC_AUDIO_SAMPLE_FMT_S24]    = {.name =  "s24", .bits = 0, .planar = 0,
                                  .altform = RC_AUDIO_SAMPLE_FMT_S24P},
};

const char *rc_get_sample_fmt_name(enum rc_audio_sample_fmt sample_fmt)
{
    if (sample_fmt < 0 || sample_fmt >= RC_AUDIO_SAMPLE_FMT_NB)
        return NULL;
    return sample_fmt_info[sample_fmt].name;
}

enum rc_audio_sample_fmt rc_get_sample_fmt(const char *name)
{
    rc_s32 i;

    for (i = 0; i < RC_AUDIO_SAMPLE_FMT_NB; i++)
        if (!strcmp(sample_fmt_info[i].name, name))
            return i;
    return RC_AUDIO_SAMPLE_FMT_NONE;
}

enum rc_audio_sample_fmt rc_get_alt_sample_fmt(enum rc_audio_sample_fmt sample_fmt, rc_s32 planar)
{
    if (sample_fmt < 0 || sample_fmt >= RC_AUDIO_SAMPLE_FMT_NB)
        return RC_AUDIO_SAMPLE_FMT_NONE;
    if (sample_fmt_info[sample_fmt].planar == planar)
        return sample_fmt;
    return sample_fmt_info[sample_fmt].altform;
}

enum rc_audio_sample_fmt rc_get_packed_sample_fmt(enum rc_audio_sample_fmt sample_fmt)
{
    if (sample_fmt < 0 || sample_fmt >= RC_AUDIO_SAMPLE_FMT_NB)
        return RC_AUDIO_SAMPLE_FMT_NONE;
    if (sample_fmt_info[sample_fmt].planar)
        return sample_fmt_info[sample_fmt].altform;
    return sample_fmt;
}

enum rc_audio_sample_fmt rc_get_planar_sample_fmt(enum rc_audio_sample_fmt sample_fmt)
{
    if (sample_fmt < 0 || sample_fmt >= RC_AUDIO_SAMPLE_FMT_NB)
        return RC_AUDIO_SAMPLE_FMT_NONE;
    if (sample_fmt_info[sample_fmt].planar)
        return sample_fmt;
    return sample_fmt_info[sample_fmt].altform;
}

char *rc_get_sample_fmt_string(char *buf, rc_s32 buf_size,
                               enum rc_audio_sample_fmt sample_fmt)
{
    /** print header */
    if (sample_fmt < 0)
        snprintf(buf, buf_size, "name   depth");
    else if (sample_fmt < RC_AUDIO_SAMPLE_FMT_NB) {
        struct sample_fmt_info info = sample_fmt_info[sample_fmt];

        snprintf(buf, buf_size, "%-6s   %2d", info.name, info.bits);
    }

    return buf;
}

rc_s32 rc_get_bytes_per_sample(enum rc_audio_sample_fmt sample_fmt)
{
     return sample_fmt < 0 || sample_fmt >= RC_AUDIO_SAMPLE_FMT_NB ?
            0 : sample_fmt_info[sample_fmt].bits >> 3;
}

rc_s32 rc_samples_fmt_is_planar(enum rc_audio_sample_fmt sample_fmt)
{
    if (sample_fmt < 0 || sample_fmt >= RC_AUDIO_SAMPLE_FMT_NB)
        return 0;
    return sample_fmt_info[sample_fmt].planar;
}

rc_s32 rc_samples_get_buffer_size(rc_s32 *linesize, rc_s32 nb_channels, rc_s32 nb_samples,
                                  enum rc_audio_sample_fmt sample_fmt, rc_s32 align)
{
    rc_s32 line_size;
    rc_s32 sample_size = rc_get_bytes_per_sample(sample_fmt);
    rc_s32 planar      = rc_samples_fmt_is_planar(sample_fmt);

    /** validate parameter ranges */
    if (!sample_size || nb_samples <= 0 || nb_channels <= 0)
        return RC_ERR_ILLEGAL_PARAM;

    /** auto-select alignment if not specified */
    if (!align) {
        if (nb_samples > rc_s32_max - 31)
            return RC_ERR_ILLEGAL_PARAM;
        align = 1;
        nb_samples = rc_align(nb_samples, 32);
    }

    /** check for integer overflow */
    if (nb_channels > rc_s32_max / align ||
        (rc_s64)nb_channels * nb_samples > (rc_s32_max - (align * nb_channels)) / sample_size)
        return RC_ERR_ILLEGAL_PARAM;

    line_size = planar ? rc_align(nb_samples * sample_size,               align) :
                         rc_align(nb_samples * sample_size * nb_channels, align);
    if (linesize)
        *linesize = line_size;

    return planar ? line_size * nb_channels : line_size;
}

rc_s32 rc_samples_fill_arrays(rc_u8 **audio_data, rc_s32 *linesize, const rc_u8 *buf,
                              rc_s32 nb_channels, rc_s32 nb_samples,
                              enum rc_audio_sample_fmt sample_fmt, rc_s32 align)
{
    rc_s32 ch, planar, buf_size, line_size;

    planar   = rc_samples_fmt_is_planar(sample_fmt);
    buf_size = rc_samples_get_buffer_size(&line_size, nb_channels, nb_samples,
                                          sample_fmt, align);
    if (buf_size < 0)
        return buf_size;

    if (linesize)
        *linesize = line_size;

    memset(audio_data, 0, planar
                          ? sizeof(*audio_data) * nb_channels
                          : sizeof(*audio_data));

    if (!buf)
        return buf_size;

    audio_data[0] = (rc_u8 *)buf;
    for (ch = 1; planar && ch < nb_channels; ch++)
        audio_data[ch] = audio_data[ch-1] + line_size;

    return buf_size;
}

rc_s32 rc_samples_alloc(rc_u8 **audio_data, rc_s32 *linesize,
                        rc_s32 nb_channels, rc_s32 nb_samples,
                        enum rc_audio_sample_fmt sample_fmt, rc_s32 align)
{
    rc_u8 *buf;
    rc_s32 size = rc_samples_get_buffer_size(NULL, nb_channels, nb_samples,
                                          sample_fmt, align);
    if (size < 0)
        return size;

    buf = rc_malloc(size);
    if (!buf)
        return RC_ERR_NOMEM;

    size = rc_samples_fill_arrays(audio_data, linesize, buf, nb_channels,
                                  nb_samples, sample_fmt, align);
    if (size < 0) {
        rc_free(buf);
        return size;
    }

    rc_samples_set_silence(audio_data, 0, nb_samples, nb_channels, sample_fmt);

    return size;
}

rc_s32 rc_samples_alloc_array_and_samples(rc_u8 ***audio_data, rc_s32 *linesize,
                                          rc_s32 nb_channels, rc_s32 nb_samples,
                                          enum rc_audio_sample_fmt sample_fmt, rc_s32 align)
{
    rc_s32 ret, nb_planes = rc_samples_fmt_is_planar(sample_fmt) ? nb_channels : 1;

    *audio_data = rc_calloc(nb_planes * sizeof(**audio_data));
    if (!*audio_data)
        return RC_ERR_NOMEM;
    ret = rc_samples_alloc(*audio_data, linesize, nb_channels,
                           nb_samples, sample_fmt, align);
    if (ret < 0)
        rc_freep(audio_data);
    return ret;
}

rc_s32 rc_samples_copy(rc_u8 **dst, rc_u8 * const *src,
                       rc_s32 dst_offset, rc_s32 src_offset,
                       rc_s32 nb_samples, rc_s32 nb_channels,
                       enum rc_audio_sample_fmt sample_fmt)
{
    rc_s32 planar      = rc_samples_fmt_is_planar(sample_fmt);
    rc_s32 planes      = planar ? nb_channels : 1;
    rc_s32 block_align = rc_get_bytes_per_sample(sample_fmt) * (planar ? 1 : nb_channels);
    rc_s32 data_size   = nb_samples * block_align;
    rc_s32 i;

    dst_offset *= block_align;
    src_offset *= block_align;

    if ((dst[0] < src[0] ? src[0] - dst[0] : dst[0] - src[0]) >= data_size) {
        for (i = 0; i < planes; i++)
            memcpy(dst[i] + dst_offset, src[i] + src_offset, data_size);
    } else {
        for (i = 0; i < planes; i++)
            memmove(dst[i] + dst_offset, src[i] + src_offset, data_size);
    }

    return 0;
}

rc_s32 rc_samples_set_silence(rc_u8 **audio_data, rc_s32 offset,
                              rc_s32 nb_samples, rc_s32 nb_channels,
                              enum rc_audio_sample_fmt sample_fmt)
{
    rc_s32 planar      = rc_samples_fmt_is_planar(sample_fmt);
    rc_s32 planes      = planar ? nb_channels : 1;
    rc_s32 block_align = rc_get_bytes_per_sample(sample_fmt) * (planar ? 1 : nb_channels);
    rc_s32 data_size   = nb_samples * block_align;
    rc_s32 fill_char   = (sample_fmt == RC_AUDIO_SAMPLE_FMT_U8 ||
                          sample_fmt == RC_AUDIO_SAMPLE_FMT_U8P) ? 0x80 : 0x00;
    rc_s32 i;

    offset *= block_align;

    for (i = 0; i < planes; i++)
        memset(audio_data[i] + offset, fill_char, data_size);

    return 0;
}

rc_bool rc_samples_is_24bit(enum rc_audio_sample_fmt sample_fmt)
{
    return ((sample_fmt == RC_AUDIO_SAMPLE_FMT_S24) || (sample_fmt == RC_AUDIO_SAMPLE_FMT_S24P));
}

