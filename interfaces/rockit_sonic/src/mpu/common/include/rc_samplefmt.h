// SPDX-License-Identifier: GPL-2.0
/*
 * Audio sample format related convenience functions
 *
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd
 */
#ifndef __COMMON_INCLUDE_RC_SAMPLEFMT_H__
#define __COMMON_INCLUDE_RC_SAMPLEFMT_H__

#include "rc_type.h"
#include "rc_comm_audio.h"

/**
 * Audio sample formats
 *
 * - The data described by the sample format is always in native-endian order.
 *   Sample values can be expressed by native C types, hence the lack of a signed
 *   24-bit sample format even though it is a common raw audio data format.
 *
 * - The floating-point formats are based on full volume being in the range
 *   [-1.0, 1.0]. Any values outside this range are beyond full volume level.
 *
 * - The data layout as used in rc_samples_fill_arrays() and elsewhere is as
 *   follows:
 *
 * @par
 * For planar sample formats, each audio channel is in a separate data plane,
 * and linesize is the buffer size, in bytes, for a single plane. All data
 * planes must be the same size. For packed sample formats, only the first data
 * plane is used, and samples for each channel are interleaved. In this case,
 * linesize is the buffer size, in bytes, for the 1 plane.
 *
 */

/**
 * Return the name of sample_fmt, or NULL if sample_fmt is not
 * recognized.
 */
const char *rc_get_sample_fmt_name(enum rc_audio_sample_fmt sample_fmt);

/**
 * Return a sample format corresponding to name, or RC_AUDIO_SAMPLE_FMT_NONE
 * on error.
 */
enum rc_audio_sample_fmt rc_get_sample_fmt(const char *name);

/**
 * Return the planar<->packed alternative form of the given sample format, or
 * RC_AUDIO_SAMPLE_FMT_NONE on error. If the passed sample_fmt is already in the
 * requested planar/packed format, the format returned is the same as the
 * input.
 */
enum rc_audio_sample_fmt rc_get_alt_sample_fmt(enum rc_audio_sample_fmt sample_fmt,
                                               rc_s32 planar);

/**
 * Get the packed alternative form of the given sample format.
 *
 * If the passed sample_fmt is already in packed format, the format returned is
 * the same as the input.
 *
 * @return the packed alternative form of the given sample format or
 *         RC_AUDIO_SAMPLE_FMT_NONE on error.
 */
enum rc_audio_sample_fmt rc_get_packed_sample_fmt(enum rc_audio_sample_fmt sample_fmt);

/**
 * Get the planar alternative form of the given sample format
 *
 * If the passed sample_fmt is already in planar format, the format returned is
 * the same as the input.
 *
 * @return the planar alternative form of the given sample format or
 *         RC_AUDIO_SAMPLE_FMT_NONE on error.
 */
enum rc_audio_sample_fmt rc_get_planar_sample_fmt(enum rc_audio_sample_fmt sample_fmt);

/**
 * Generate a string corresponding to the sample format with
 * sample_fmt, or a header if sample_fmt is negative.
 *
 * @param buf the buffer where to write the string
 * @param buf_size the size of buf
 * @param sample_fmt the number of the sample format to print the
 *  corresponding info string, or a negative value to print the
 *  corresponding header.
 * @return the pointer to the filled buffer or NULL if sample_fmt is
 *  unknown or in case of other errors
 */
char *rc_get_sample_fmt_string(char *buf, rc_s32 buf_size,
                               enum rc_audio_sample_fmt sample_fmt);

/**
 * Return number of bytes per sample
 *
 * @param sample_fmt the sample format
 * @return number of bytes per sample or zero if unknown for the given
 *  sample format
 */
rc_s32 rc_get_bytes_per_sample(enum rc_audio_sample_fmt sample_fmt);

/**
 * Check if the sample format is planar
 *
 * @param sample_fmt the sample format to inspect
 * @return 1 if the sample format is planar, 0 if it is interleaved
 */
rc_s32 rc_samples_fmt_is_planar(enum rc_audio_sample_fmt sample_fmt);

/**
 * Get the required buffer size for the given audio parameters.
 *
 * @param[out] linesize calculated linesize, may be NULL
 * @param nb_channels   the number of channels
 * @param nb_samples    the number of samples in a single channel
 * @param sample_fmt    the sample format
 * @param align         buffer size alignment (0 = default, 1 = no alignment)
 * @return              required buffer size, or negative error code on failure
 */
rc_s32 rc_samples_get_buffer_size(rc_s32 *linesize, rc_s32 nb_channels, rc_s32 nb_samples,
                                  enum rc_audio_sample_fmt sample_fmt, rc_s32 align);

/**
 * Fill plane data pointers and linesize for samples with sample
 * format sample_fmt.
 *
 * The audio_data array is filled with the pointers to the samples data planes:
 * for planar, set the start point of each channel's data within the buffer,
 * for packed, set the start point of the entire buffer only.
 *
 * The value pointed to by linesize is set to the aligned size of each
 * channel's data buffer for planar layout, or to the aligned size of the
 * buffer for all channels for packed layout.
 *
 * The buffer in buf must be big enough to contain all the samples
 * (use rc_samples_get_buffer_size() to compute its minimum size),
 * otherwise the audio_data pointers will point to invalid data.
 *
 * @see enum rc_audio_sample_fmt
 * The documentation for rc_audio_sample_fmt describes the data layout.
 *
 * @param[out] audio_data  array to be filled with the pointer for each channel
 * @param[out] linesize    calculated linesize, may be NULL
 * @param buf              the pointer to a buffer containing the samples
 * @param nb_channels      the number of channels
 * @param nb_samples       the number of samples in a single channel
 * @param sample_fmt       the sample format
 * @param align            buffer size alignment (0 = default, 1 = no alignment)
 * @return                 minimum size in bytes required for the buffer on success,
 *                         or a negative error code on failure
 */
rc_s32 rc_samples_fill_arrays(rc_u8 **audio_data, rc_s32 *linesize, const rc_u8 *buf,
                              rc_s32 nb_channels, rc_s32 nb_samples,
                              enum rc_audio_sample_fmt sample_fmt, rc_s32 align);

/**
 * Allocate a samples buffer for nb_samples samples, and fill data pointers and
 * linesize accordingly.
 * The allocated samples buffer can be freed by using rc_freep(&audio_data[0])
 * Allocated data will be initialized to silence.
 *
 * @see enum rc_audio_sample_fmt
 * The documentation for rc_audio_sample_fmt describes the data layout.
 *
 * @param[out] audio_data  array to be filled with the pointer for each channel
 * @param[out] linesize    aligned size for audio buffer(s), may be NULL
 * @param nb_channels      number of audio channels
 * @param nb_samples       number of samples per channel
 * @param sample_fmt       the sample format
 * @param align            buffer size alignment (0 = default, 1 = no alignment)
 * @return                 >=0 on success or a negative error code on failure
 * @todo return the size of the allocated buffer in case of success at the next bump
 * @see rc_samples_fill_arrays()
 * @see rc_samples_alloc_array_and_samples()
 */
rc_s32 rc_samples_alloc(rc_u8 **audio_data, rc_s32 *linesize,
                        rc_s32 nb_channels, rc_s32 nb_samples,
                        enum rc_audio_sample_fmt sample_fmt, rc_s32 align);

/**
 * Allocate a data pointers array, samples buffer for nb_samples
 * samples, and fill data pointers and linesize accordingly.
 *
 * This is the same as rc_samples_alloc(), but also allocates the data
 * pointers array.
 *
 * @see rc_samples_alloc()
 */
rc_s32 rc_samples_alloc_array_and_samples(rc_u8 ***audio_data, rc_s32 *linesize,
                                          rc_s32 nb_channels, rc_s32 nb_samples,
                                          enum rc_audio_sample_fmt sample_fmt, rc_s32 align);

/**
 * Copy samples from src to dst
 *
 * @param dst destination array of pointers to data planes
 * @param src source array of pointers to data planes
 * @param dst_offset offset in samples at which the data will be written to dst
 * @param src_offset offset in samples at which the data will be read from src
 * @param nb_samples number of samples to be copied
 * @param nb_channels number of audio channels
 * @param sample_fmt audio sample format
 */
rc_s32 rc_samples_copy(rc_u8 **dst, rc_u8 * const *src,
                       rc_s32 dst_offset, rc_s32 src_offset,
                       rc_s32 nb_samples, rc_s32 nb_channels,
                       enum rc_audio_sample_fmt sample_fmt);

/**
 * Fill an audio buffer with silence
 *
 * @param audio_data  array of pointers to data planes
 * @param offset      offset in samples at which to start filling
 * @param nb_samples  number of samples to fill
 * @param nb_channels number of audio channels
 * @param sample_fmt  audio sample format
 */
rc_s32 rc_samples_set_silence(rc_u8 **audio_data, rc_s32 offset,
                              rc_s32 nb_samples, rc_s32 nb_channels,
                              enum rc_audio_sample_fmt sample_fmt);


rc_bool rc_samples_is_24bit(enum rc_audio_sample_fmt sample_fmt);

#if CONFIG_OS_ANDROID
rc_s32 rc_samples_fmt_to_rc(rc_s32 alsa_fmt);
rc_s32 rc_samples_fmt_to_alsa(rc_s32 rc_fmt);
#endif

#endif  // __COMMON_INCLUDE_RC_SAMPLEFMT_H__
