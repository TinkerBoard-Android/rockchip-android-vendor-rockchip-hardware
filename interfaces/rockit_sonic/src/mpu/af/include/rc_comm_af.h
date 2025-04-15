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
#ifndef _INCLUDE_RC_COMM_AF_H__
#define _INCLUDE_RC_COMM_AF_H__
#include "rc_errno.h"
#include "rc_comm_audio.h"

#ifdef __cplusplus
extern "C" {
#endif /** __cplusplus */

enum rc_af_type {
    RC_AF_TYPE_VOCAL    = 0,
    RC_AF_TYPE_3A       = 1,
    RC_AF_TYPE_EQ_DRC   = 2,
    RC_AF_TYPE_HOWLING  = 3,
    RC_AF_TYPE_RKSTUDIO = 4,
    RC_AF_TYPE_RHYTHM   = 5,

    RC_AF_TYPE_RESAMPLE = 10,
    RC_AF_TYPE_MIXER    = 11,
    RC_AF_TYPE_MICREF   = 12,
    RC_AF_TYPE_BUTT
};

struct rc_af_attr {
    enum rc_af_type type;    /** AF type */
    rc_s32 input_buf_cnt;       /** Max number of input buffer queues */
    rc_s32 output_buf_cnt;      /** The number of output buffers */
    rc_s32 output_buf_size;     /** The Size of output buffer */

    union {
        struct rc_audio_vocal_separate_attr vocal;
        struct rc_audio_resample_attr smp;
        struct rc_audio_mixer_attr mix;
        struct rc_audio_howling_attr howling;
        struct rc_audio_micref_attr micref;
        struct rc_audio_eqdrc_attr eqdrc;
        struct rc_audio_rkstudio_attr rkstudio;
        struct rc_audio_rhythm_attr rhythm;
    };
};

/** At lease one parameter is illagal, eg. an illegal enumeration value  */
#define RC_ERR_AF_ILLEGAL_PARAM     RC_DEF_ERR(RC_MOD_AF, RC_ERR_ILLEGAL_PARAM)
/** Using a NULL point */
#define RC_ERR_AF_NULL_PTR          RC_DEF_ERR(RC_MOD_AF, RC_ERR_NULL_PTR)
/** Failure caused by malloc memory */
#define RC_ERR_AF_NOMEM             RC_DEF_ERR(RC_MOD_AF, RC_ERR_NOMEM)
/** Send/Get buffer again */
#define RC_ERR_AF_RETRY             RC_DEF_ERR(RC_MOD_AF, RC_ERR_RETRY)
/** Operation is not supported */
#define RC_ERR_AF_UNSUPPORT         RC_DEF_ERR(RC_MOD_AF, RC_ERR_UNSUPPORT)
/** Operation is not permitted */
#define RC_ERR_AF_NOT_PERM          RC_DEF_ERR(RC_MOD_AF, RC_ERR_NOT_PERM)
/** No data in buffer or list is empty */
#define RC_ERR_AF_EMPTY             RC_DEF_ERR(RC_MOD_AF, RC_ERR_EMPTY)
/** No buffer for new data or list is full */
#define RC_ERR_AF_FULL              RC_DEF_ERR(RC_MOD_AF, RC_ERR_FULL)
/** Group/Channel exists */
#define RC_ERR_AF_EXIST             RC_DEF_ERR(RC_MOD_AF, RC_ERR_EXIST)
/** Group/Channel unexists */
#define RC_ERR_AF_UNEXIST           RC_DEF_ERR(RC_MOD_AF, RC_ERR_UNEXIST)
/** Try to enable or initialize system, before configing attribute */
#define RC_ERR_AF_NOT_CONFIG        RC_DEF_ERR(RC_MOD_AF, RC_ERR_NOT_CONFIG)
/** System is not ready, had not initialed or loaded */
#define RC_ERR_AF_NOT_READY         RC_DEF_ERR(RC_MOD_AF, RC_ERR_NOT_READY)
/** Invlalid group ID */
#define RC_ERR_AF_INVALID_GRPID     RC_DEF_ERR(RC_MOD_AF, RC_ENO_INVALID_GRPID)
/** Invlalid channel ID */
#define RC_ERR_AF_INVALID_CHNID     RC_DEF_ERR(RC_MOD_AF, RC_ENO_INVALID_CHNID)

#ifdef __cplusplus
}
#endif /** End of #ifdef __cplusplus */

#endif  // _INCLUDE_RC_COMM_AF_H__
