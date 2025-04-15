// SPDX-License-Identifier: GPL-2.0
/*
 * Common audio output header
 *
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd
 */
#ifndef __MPU_INCLUDE_RC_COMM_AO_H__
#define __MPU_INCLUDE_RC_COMM_AO_H__

#include "rc_type.h"
#include "rc_errno.h"
#include "rc_comm_audio.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /** __cplusplus */

/** At lease one parameter is illagal, eg. an illegal enumeration value  */
#define RC_ERR_AO_ILLEGAL_PARAM       RC_DEF_ERR(RC_MOD_AO, RC_ERR_ILLEGAL_PARAM)
/** Using a NULL point */
#define RC_ERR_AO_NULL_PTR            RC_DEF_ERR(RC_MOD_AO, RC_ERR_NULL_PTR)
/** Failure caused by malloc memory */
#define RC_ERR_AO_NOMEM               RC_DEF_ERR(RC_MOD_AO, RC_ERR_NOMEM)
/** Operation is not supported */
#define RC_ERR_AO_UNSUPPORT           RC_DEF_ERR(RC_MOD_AO, RC_ERR_UNSUPPORT)
/** Failure caused by request buffer */
#define RC_ERR_AO_NO_BUFF             RC_DEF_ERR(RC_MOD_AO, RC_ERR_NOBUF)
/** Channel exists */
#define RC_ERR_AO_EXIST               RC_DEF_ERR(RC_MOD_AO, RC_ENO_EXIST)
/** Channel unexists */
#define RC_ERR_AO_UNEXIST             RC_DEF_ERR(RC_MOD_AO, RC_ENO_UNEXIST)
/** Invlalid channel ID */
#define RC_ERR_AO_INVALID_CHNID       RC_DEF_ERR(RC_MOD_AO, RC_ENO_INVALID_CHNID)
/** Underrun */
#define RC_ERR_AO_UNDERRUN            RC_DEF_ERR(RC_MOD_AO, RC_ENO_EMPTY)

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /** End of #ifdef __cplusplus */

#endif  // __MPU_INCLUDE_RC_COMM_AO_H__
