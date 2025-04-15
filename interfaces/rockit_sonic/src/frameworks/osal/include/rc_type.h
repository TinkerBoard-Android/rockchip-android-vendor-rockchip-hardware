// SPDX-License-Identifier: GPL-2.0
/*
 * Integer declarations for architectures
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __OSAL_INCLUDE_RC_TYPE_H__
#define __OSAL_INCLUDE_RC_TYPE_H__

#ifndef NULL
#define NULL     0L
#endif

#ifndef BIT
#define BIT(nr)  (1UL << (nr))
#endif

#ifndef rc_bool
#define rc_bool  char
#endif
#ifndef rc_true
#define rc_true  1
#endif
#ifndef rc_false
#define rc_false 0
#endif

#define rc_s16_min            (-0x7FFF-1)
#define rc_s16_max            (32767)
#define rc_u32_max            (0xffffffff)
#define rc_s32_min            (-0x7fffffff - 1)
#define rc_s32_max            (2147483647)
#define rc_s64_min            (-0x7fffffffffffffffLL-1)
#define rc_s64_max            (0x7fffffffffffffffLL)
#define rc_u64_max            (0xffffffffffffffffLL)

typedef unsigned char         rc_u8;
typedef unsigned short        rc_u16;
typedef unsigned int          rc_u32;
typedef unsigned long long    rc_u64;
typedef signed char           rc_s8;
typedef signed short          rc_s16;
typedef signed int            rc_s32;
typedef long long             rc_s64;
typedef float                 rc_float;
typedef double                rc_double;

typedef void *(*schedfunc_t)(void *opaque);

#ifdef __compiler_offsetof
#define rc_offsetof(TYPE, MEMBER) __compiler_offsetof(TYPE, MEMBER)
#else
#define rc_offsetof(TYPE, MEMBER) ((int)(unsigned long) &((TYPE *)0)->MEMBER)
#endif

#define rc_container_of(ptr, type, member) ({                 \
    const __typeof__(((type *)0)->member) *__mptr = (ptr);    \
    (type *)((char *)__mptr - rc_offsetof(type, member)); })

#endif  // __OSAL_INCLUDE_RC_TYPE_H__
