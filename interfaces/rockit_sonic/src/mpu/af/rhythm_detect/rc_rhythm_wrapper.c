/*
 * Copyright 2025 Rockchip Electronics Co. LTD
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
#define LOG_TAG "rc_rhythm_wrapper"

#include <pthread.h>
#include <dlfcn.h>

#include "rc_rhythm_wrapper.h"
#include "rc_type.h"
#include "rc_malloc.h"
#include "rc_errno.h"
#include "rc_log.h"

#define LIB_RHYTHM_NAME     "librkaudio_rhythm_effect.so"

typedef void* (*fn_rkaudio_rhythm_init)(int rate, int bits, int src_chan, void *param);
typedef void (*fn_rkaudio_rhythm_destory)(void* st_ptr);
typedef int (*fn_rkaudio_rhythm_short)(void *st_ptr, short *in, short *out, int in_size);
typedef void (*fn_rkaudio_rhythm_param_printf)(void *param);
typedef short (*fn_rkaudio_rhythm_state_invoke)(void *st_ptr, Rtythm type);
typedef float* (*fn_rkaudio_rhythm_address_invoke)(void *st_ptr, Rtythm type);

struct rc_rhythm_func {
    fn_rkaudio_rhythm_init init;
    fn_rkaudio_rhythm_destory destroy;
    fn_rkaudio_rhythm_short process;
    fn_rkaudio_rhythm_param_printf printf;
    fn_rkaudio_rhythm_state_invoke state_invoke;
    fn_rkaudio_rhythm_address_invoke address_invoke;
};
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static void *g_lib_handle = NULL;
static struct rc_rhythm_func *g_api = NULL;

static rc_s32 check_rhythm_lib_loaded(void)
{
    pthread_mutex_lock(&g_lock);

    if (g_api) {
        pthread_mutex_unlock(&g_lock);
        return RC_OK;
    }

    g_lib_handle = dlopen(LIB_RHYTHM_NAME, RTLD_LAZY);
    if (g_lib_handle == NULL) {
        RC_LOGE("load %s fail, error %s", LIB_RHYTHM_NAME, dlerror());
        return -1;
    }

    g_api = (struct rc_rhythm_func *)rc_calloc(sizeof(struct rc_rhythm_func));
    g_api->init = (fn_rkaudio_rhythm_init)dlsym(g_lib_handle, "rkaudio_rhythm_init");
    g_api->destroy = (fn_rkaudio_rhythm_destory)dlsym(g_lib_handle, "rkaudio_rhythm_destory");
    g_api->process = (fn_rkaudio_rhythm_short)dlsym(g_lib_handle, "rkaudio_rhythm_short");
    g_api->printf = (fn_rkaudio_rhythm_param_printf)dlsym(
                                g_lib_handle, "rkaudio_rhythm_param_printf");
    g_api->state_invoke = (fn_rkaudio_rhythm_state_invoke)dlsym(
                                g_lib_handle, "rkaudio_rhythm_state_invoke");
    g_api->address_invoke = (fn_rkaudio_rhythm_address_invoke)dlsym(
                                g_lib_handle, "rkaudio_rhythm_address_invoke");

    if (g_api->init == NULL || g_api->destroy == NULL ||
        g_api->process == NULL || g_api->printf == NULL ||
        g_api->state_invoke == NULL || g_api->address_invoke == NULL) {
        RC_LOGE("failed to dlopen, error: %s", dlerror());
        goto __FAILED;
    }

    pthread_mutex_unlock(&g_lock);

    return RC_OK;
__FAILED:
    if (g_lib_handle) {
        dlclose(g_lib_handle);
        g_lib_handle = NULL;
    }
    pthread_mutex_unlock(&g_lock);
    return -1;
}

#define RHYTHM_CHECK_LIB_LOADED(ret)                        \
    do {                                                    \
        rc_s32 loaded_ret = check_rhythm_lib_loaded();      \
        if (loaded_ret != RC_OK) {                          \
            return ret;                                     \
        }                                                   \
    } while (0)

void* rc_rkaudio_rhythm_init(int rate, int bits, int src_chan, void *param)
{
    RHYTHM_CHECK_LIB_LOADED(NULL);

    return g_api->init(rate, bits, src_chan, param);
}

void rc_rkaudio_rhythm_destory(void* st_ptr)
{
    RHYTHM_CHECK_LIB_LOADED();

    g_api->destroy(st_ptr);
}

int rc_rkaudio_rhythm_short(void *st_ptr, short *in, short *out, int in_size)
{
    RHYTHM_CHECK_LIB_LOADED(RC_ERR_NOT_READY);

    return g_api->process(st_ptr, in, out, in_size);
}

void rc_rkaudio_rhythm_param_printf(void *param)
{
    RHYTHM_CHECK_LIB_LOADED();

    g_api->printf(param);
}

short rc_rkaudio_rhythm_state_invoke(void *st_ptr, Rtythm type)
{
    RHYTHM_CHECK_LIB_LOADED(0);

    return g_api->state_invoke(st_ptr, type);
}

float *rc_rkaudio_rhythm_address_invoke(void *st_ptr, Rtythm type)
{
    RHYTHM_CHECK_LIB_LOADED(0);

    return g_api->address_invoke(st_ptr, type);
}