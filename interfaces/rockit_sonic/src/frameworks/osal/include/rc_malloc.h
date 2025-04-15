// SPDX-License-Identifier: GPL-2.0
/*
 * OSAL malloc and free function header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __OSAL_INCLUDE_RC_MALLOC_H__
#define __OSAL_INCLUDE_RC_MALLOC_H__

#include "rc_type.h"

#define rc_malloc_array(count, size)        \
    rc_malloc((count) * (size))

#define rc_malloc_check(size, goto_pos)     \
    ({                                      \
        void *ptr = rc_malloc(size);        \
        if (ptr == NULL)                    \
            goto goto_pos;                  \
        ptr;                                \
    })

#define rc_calloc_check(size, goto_pos)     \
    ({                                      \
        void *ptr = rc_calloc(size);        \
        if (ptr == NULL)                    \
            goto goto_pos;                  \
        ptr;                                \
    })

#define rc_safe_free(p)                     \
    do {                                    \
        if (p) {                            \
            rc_free(p);                     \
            (p) = NULL;                     \
        }                                   \
    } while (0)

void *rc_malloc(rc_u32 size);
void *rc_calloc(rc_u32 size);
void *rc_realloc(void *ptr, rc_u32 size);
void  rc_free(const void *addr);
void *rc_memdup(const void *p, rc_u32 size);

/*
 * This function primarily exhibits differences when
 * used in the kernel: when allocating memory with it,
 * the allocated memory is not physically contiguous.
 * It is recommended to use this function when allocating
 * large blocks of memory exceeding 4KB.
 */
void *rc_malloc_blk(rc_u32 size);
void  rc_free_blk(const void *addr);
void  rc_freep(void *arg);
rc_s32 rc_reallocp(void *ptr, rc_s32 size);

#endif  // __OSAL_INCLUDE_RC_MALLOC_H__
