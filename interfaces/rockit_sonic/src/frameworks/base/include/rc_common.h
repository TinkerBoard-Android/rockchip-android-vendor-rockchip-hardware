// SPDX-License-Identifier: GPL-2.0
/*
 * System common tool macro definition
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __BASE_INCLUDE_RC_COMMON_H__
#define __BASE_INCLUDE_RC_COMMON_H__

#include "rc_type.h"

#define rc_abs(x)                     ((x) < (0) ? -(x) : (x))
#define rc_clip(a, l, h)              ((a) < (l) ? (l) : ((a) > (h) ? (h) : (a)))
#define rc_clip_uint8(a)              (((a) & (~0xFF)) ? ((~a) >> 31) : (a))
#define rc_clip_uint16(a)             (((a) & (~0xFFFF)) ? ((~a) >> 31) : (a))
#define rc_clip_int16(a)              ((((a) + 0x8000U) & ~0xFFFF) ? \
                                                    (((a) >> 31) ^ 0x7FFF) : (a))

#define rc_max(a, b)                  ((a) > (b) ? (a) : (b))
#define rc_max3(a, b, c)              rc_max(rc_max(a, b), c)
#define rc_max4(a, b, c, d)           rc_max((a), rc_max3((b), (c), (d)))
#define rc_min(a, b)                  ((a) > (b) ? (b) : (a))
#define rc_min3(a, b, c)              rc_min(rc_min(a, b), c)
#define rc_min4(a, b, c, d)           rc_min((a), rc_min3((b), (c), (d)))

#define rc_array_elems(a)             (sizeof(a) / sizeof((a)[0]))
#define rc_align(x, a)                (((x) + (a) - 1) & ~((a) - 1))
#define rc_align_down(x, a)           ((x) & ~((a) - 1))
#define rc_align_odd(x, a)            (rc_align(x, a) | a)
#define rc_align_16(x)                rc_align(x, 16)
#define rc_align_64(x)                rc_align(x, 64)
#define rc_align_256(x)               rc_align(x, 256)
#define rc_align_256_odd(x)           (rc_align(x, 256) | 256)

#define rc_mb(x)                      ((x) * 1024 * 1024)
#define rc_sec(x)                     ((x) * 1000000)
#define rc_msec(x)                    ((x) * 1000)

#define rc_find_map_value(input, map, size, key, value, def_val)              \
    ({                                                                        \
        rc_u32 i = 0;                                                         \
        typeof(def_val) result = (def_val);                                   \
        for (i = 0; i < size; i++) {                                          \
            if (input == map[i].key) {                                        \
                result = map[i].value;                                        \
                break;                                                        \
            }                                                                 \
        }                                                                     \
        result;                                                               \
    })

#endif  // __BASE_INCLUDE_RC_COMMON_H__
