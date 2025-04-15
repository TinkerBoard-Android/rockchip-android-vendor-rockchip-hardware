// SPDX-License-Identifier: GPL-2.0
/*
 * System error code definition
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __BASE_INCLUDE_RC_ERRNO_H__
#define __BASE_INCLUDE_RC_ERRNO_H__

#include "rc_type.h"

#define RC_ERROR(e) (-(e))
#define RC_ERR_APPID (0x80000000L + 0x20000000L)
/**
 * |----------------------------------------------------------------|
 * |  1  |   APP_ID   |     MOD_ID      |          ERR_ID           |
 * |----------------------------------------------------------------|
 * |<----><--5bits----><-----10bits-----><---------16bits---------->|
 */
#define RC_DEF_ERR(module, errid) \
    ((rc_s32)((RC_ERR_APPID) | ((module) << 16) | (errid)))

enum rc_mod_id {
    RC_MOD_COMMON      = 0x0,
    RC_MOD_ADEC        = 0x10,
    RC_MOD_AENC        = 0x11,
    RC_MOD_AF          = 0x12,
    RC_MOD_AI          = 0x13,
    RC_MOD_AMIX        = 0x14,
    RC_MOD_AO          = 0x15,
    RC_MOD_AVS         = 0x16,
    RC_MOD_GDC         = 0x17,
    RC_MOD_RGN         = 0x18,
    RC_MOD_TDE         = 0x19,
    RC_MOD_PVS         = 0x1A,
    RC_MOD_VDEC        = 0x1B,
    RC_MOD_VENC        = 0x1C,
    RC_MOD_VGS         = 0x1D,
    RC_MOD_VI          = 0x1E,
    RC_MOD_VO          = 0x1F,
    RC_MOD_VPSS        = 0x20,
    RC_MOD_WBC         = 0x21,
    RC_MOD_DEMUX       = 0x22,
    RC_MOD_PARSER      = 0x23,

    RC_MOD_BUTT,
};

enum rc_errno {
    /** At lease one parameter is illegal */
    RC_ENO_ILLEGAL_PARAM  = 1,
    /** Using a NULL point */
    RC_ENO_NULL_PTR       = 2,
    /** Failure caused by malloc memory */
    RC_ENO_NOMEM          = 3,
    /** Failure caused by request buffer */
    RC_ENO_NOBUF          = 4,
    /** Operation is need retry */
    RC_ENO_RETRY          = 5,
    /** Operation or type is not supported */
    RC_ENO_UNSUPPORT      = 6,
    /** Operation is not permitted */
    RC_ENO_NOT_PERM       = 7,
    /** No data in buffer or list is empty */
    RC_ENO_EMPTY          = 8,
    /** No buffer for new data or list is full */
    RC_ENO_FULL           = 9,
    /** End of stream */
    RC_ENO_EOS            = 10,
    /** Resource exists */
    RC_ENO_EXIST          = 11,
    /** Resource unexists */
    RC_ENO_UNEXIST        = 12,

    /**
     * Resource is busy,
     * eg. destroy a chn without unregister it
     */
    RC_ENO_BUSY           = 13,

    /**
     * Bad address,
     * eg. used for copy_from_user & copy_to_user
     */
    RC_ENO_BADADDR        = 14,

    /**
     * Try to enable or initialize system, device
     * or channel, before configing attribute.
     */
    RC_ENO_NOT_CONFIG     = 15,

    /**
     * System is not ready, maybe not initialed or
     * loaded. Returning the error code when opening
     * a device file failed.
     */
    RC_ENO_NOT_READY      = 16,

    /** Invalid device ID */
    RC_ENO_INVALID_DEVID  = 17,
    /** Invalid channel ID */
    RC_ENO_INVALID_CHNID  = 18,
    /** Invalid pipe ID */
    RC_ENO_INVALID_PIPEID = 19,
    /** Invalid group ID */
    RC_ENO_INVALID_GRPID  = 20,

    /** Invalid data */
    RC_ENO_INVALID_DATA   = 21,

    /** IO operation error */
    RC_ENO_IO             = 22,
    /** Interrupt current processing and exit */
    RC_ENO_EXIT           = 23,
    /** Operation suspended and waiting */
    RC_ENO_PENDING        = 24,

    /**
     * Max common error code, private error code of all modules
     * must be greater than it.
     */
    RC_ENO_BUTT           = 63,
};

/** Common module error code */
enum rc_err_comm_code {
    RC_OK                 = 0,
    RC_ERR_ILLEGAL_PARAM  = RC_DEF_ERR(RC_MOD_COMMON, RC_ENO_ILLEGAL_PARAM),
    RC_ERR_NULL_PTR       = RC_DEF_ERR(RC_MOD_COMMON, RC_ENO_NULL_PTR),
    RC_ERR_NOMEM          = RC_DEF_ERR(RC_MOD_COMMON, RC_ENO_NOMEM),
    RC_ERR_NOBUF          = RC_DEF_ERR(RC_MOD_COMMON, RC_ENO_NOBUF),
    RC_ERR_RETRY          = RC_DEF_ERR(RC_MOD_COMMON, RC_ENO_RETRY),
    RC_ERR_UNSUPPORT      = RC_DEF_ERR(RC_MOD_COMMON, RC_ENO_UNSUPPORT),
    RC_ERR_NOT_PERM       = RC_DEF_ERR(RC_MOD_COMMON, RC_ENO_NOT_PERM),
    RC_ERR_EMPTY          = RC_DEF_ERR(RC_MOD_COMMON, RC_ENO_EMPTY),
    RC_ERR_FULL           = RC_DEF_ERR(RC_MOD_COMMON, RC_ENO_FULL),
    RC_ERR_EOS            = RC_DEF_ERR(RC_MOD_COMMON, RC_ENO_EOS),
    RC_ERR_EXIST          = RC_DEF_ERR(RC_MOD_COMMON, RC_ENO_EXIST),
    RC_ERR_UNEXIST        = RC_DEF_ERR(RC_MOD_COMMON, RC_ENO_UNEXIST),
    RC_ERR_BUSY           = RC_DEF_ERR(RC_MOD_COMMON, RC_ENO_BUSY),
    RC_ERR_BADADDR        = RC_DEF_ERR(RC_MOD_COMMON, RC_ENO_BADADDR),
    RC_ERR_NOT_CONFIG     = RC_DEF_ERR(RC_MOD_COMMON, RC_ENO_NOT_CONFIG),
    RC_ERR_NOT_READY      = RC_DEF_ERR(RC_MOD_COMMON, RC_ENO_NOT_READY),
    RC_ERR_INVALID_DATA   = RC_DEF_ERR(RC_MOD_COMMON, RC_ENO_INVALID_DATA),
    RC_ERR_IO             = RC_DEF_ERR(RC_MOD_COMMON, RC_ENO_IO),
    RC_ERR_EXIT           = RC_DEF_ERR(RC_MOD_COMMON, RC_ENO_EXIT),
    RC_ERR_PENDING        = RC_DEF_ERR(RC_MOD_COMMON, RC_ENO_PENDING),
};

#endif  // __BASE_INCLUDE_RC_ERRNO_H__
