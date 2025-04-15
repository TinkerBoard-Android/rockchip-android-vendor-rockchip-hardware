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
#define LOG_TAG "rc_rkstudio_wrapper"

#include <pthread.h>
#include <dlfcn.h>

#include "rc_rkstudio_wrapper.h"
#include "rc_type.h"
#include "rc_malloc.h"
#include "rc_errno.h"
#include "rc_log.h"

#include "rkstudio_common.h"

#define LIB_RKSTUDIO_NAME   "librkstudio.so"

typedef rc_s32     (*fn_rkstudio_get_version)(
                        rc_u16 *major, rc_u16 *minor, const char **date, const char **time);
typedef rc_s32     (*fn_rkstudio_fade_win_init)(FadeWinCoeff *fade_win_coeff, rc_s32 nWinLen);
typedef rc_s32     (*fn_rkstudio_fade_win_destroy)(FadeWinCoeff *fade_win_coeff);
typedef BlockPro  *(*fn_rkstudio_graph_init)(rc_s32 nSamplingRate, rc_s32 bitRate,
                        rc_s32 nBlockSize, FadeWinCoeff *fade_win_coeff, rc_u32 toolVersion);
typedef void       (*fn_rkstudio_graph_destroy)(BlockPro *graph);
typedef rc_s32     (*fn_rkstudio_algo_register)(RkStudioFunc *func);
typedef rc_s32     (*fn_rkstudio_algo_get_size)(BlockAlgo *algo);
typedef BlockAlgo* (*fn_rkstudio_init_own)(
                        BlockPro *graph, rc_s32 inPin, rc_s32 outPin,
                        rc_s32 algoType, void *param, rc_s32 paramSize);
typedef rc_s32     (*fn_rkstudio_destroy_own)(BlockAlgo *algo);
typedef rc_s32     (*fn_rkstudio_init)(BlockAlgo *algo);
typedef rc_s32     (*fn_rkstudio_destroy)(BlockAlgo *algo);
typedef rc_s32     (*fn_rkstudio_set)
                        (BlockAlgo *algo, void *pParam, rc_u32 nParamOff, rc_u32 nParamSize);
typedef rc_s32     (*fn_rkstudio_get)(
                        BlockAlgo *algo, void *pParam, rc_u32 nParamOff, rc_u32 *nParamSize);
typedef rc_s32     (*fn_rkstudio_process)(BlockAlgo *algo, rc_float **dataIn, rc_float **dataOut);
typedef rc_s32     (*fn_rkstudio_deinterlace)(
                        rc_u8 *in, rc_float **out, rc_s32 chn, rc_s32 nBlockSize, rc_s32 bits);
typedef rc_s32     (*fn_rkstudio_interlace)(
                        rc_float **in, rc_u8 *out, rc_s32 chn, rc_s32 nBlockSize, rc_s32 bits);

struct rc_studio_func {
    fn_rkstudio_get_version         get_version;
    fn_rkstudio_fade_win_init       fade_win_init;
    fn_rkstudio_fade_win_destroy    fade_win_destroy;
    fn_rkstudio_graph_init          graph_init;
    fn_rkstudio_graph_destroy       graph_destroy;
    fn_rkstudio_algo_register       algo_register;
    fn_rkstudio_algo_get_size       algo_get_size;
    fn_rkstudio_init_own            init_own;
    fn_rkstudio_destroy_own         destroy_own;
    fn_rkstudio_init                init;
    fn_rkstudio_destroy             destroy;
    fn_rkstudio_set                 set;
    fn_rkstudio_get                 get;
    fn_rkstudio_process             process;
    fn_rkstudio_deinterlace         deinterlace;
    fn_rkstudio_interlace           interlace;
};

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static void *g_lib_handle = NULL;
static struct rc_studio_func *g_api = NULL;

static rc_s32 check_rkstudio_lib_loaded(void)
{
    pthread_mutex_lock(&g_lock);

    if (g_api) {
        pthread_mutex_unlock(&g_lock);
        return RC_OK;
    }

    g_lib_handle = dlopen(LIB_RKSTUDIO_NAME, RTLD_LAZY);
    if (g_lib_handle == NULL) {
        RC_LOGE("load %s fail, error %s", LIB_RKSTUDIO_NAME, dlerror());
        return -1;
    }

    g_api = (struct rc_studio_func *)rc_calloc(sizeof(struct rc_studio_func));
    g_api->get_version = (fn_rkstudio_get_version)dlsym(g_lib_handle, "RKST_ALGO_GetVersion");
    g_api->fade_win_init = (fn_rkstudio_fade_win_init)dlsym(g_lib_handle, "RKST_FWIN_Init");
    g_api->fade_win_destroy = (fn_rkstudio_fade_win_destroy)
                                    dlsym(g_lib_handle, "RKST_FWIN_Destroy");
    g_api->graph_init = (fn_rkstudio_graph_init)dlsym(g_lib_handle, "RKST_ALGO_InitBlock");
    g_api->graph_destroy = (fn_rkstudio_graph_destroy)
                                    dlsym(g_lib_handle, "RKST_ALGO_DestroyBlock");
    g_api->algo_register = (fn_rkstudio_algo_register)dlsym(g_lib_handle, "RKST_ALGO_Register");
    g_api->algo_get_size = (fn_rkstudio_algo_get_size)
                                    dlsym(g_lib_handle, "RKST_ALGO_GetAlgoSize");
    g_api->init_own = (fn_rkstudio_init_own)dlsym(g_lib_handle, "RKST_ALGO_InitOwn");
    g_api->destroy_own = (fn_rkstudio_destroy_own)dlsym(g_lib_handle, "RKST_ALGO_DestroyOwn");
    g_api->init = (fn_rkstudio_init)dlsym(g_lib_handle, "RKST_ALGO_Init");
    g_api->destroy = (fn_rkstudio_destroy)dlsym(g_lib_handle, "RKST_ALGO_Destroy");
    g_api->set = (fn_rkstudio_set)dlsym(g_lib_handle, "RKST_ALGO_SetParam");
    g_api->get = (fn_rkstudio_get)dlsym(g_lib_handle, "RKST_ALGO_GetParam");
    g_api->process = (fn_rkstudio_process)dlsym(g_lib_handle, "RKST_ALGO_Process");
    g_api->deinterlace = (fn_rkstudio_deinterlace)
                                    dlsym(g_lib_handle, "skv_bytes2floats_datapoint");
    g_api->interlace = (fn_rkstudio_interlace)dlsym(g_lib_handle, "skv_floats2bytes_datapoint");

    if (g_api->get_version == NULL || g_api->fade_win_init == NULL ||
        g_api->fade_win_destroy == NULL || g_api->graph_init == NULL ||
        g_api->graph_destroy == NULL || g_api->algo_register == NULL ||
        g_api->algo_get_size == NULL || g_api->init_own == NULL ||
        g_api->destroy_own == NULL || g_api->init == NULL ||
        g_api->destroy == NULL || g_api->set == NULL ||
        g_api->get == NULL || g_api->process == NULL ||
        g_api->interlace == NULL || g_api->deinterlace == NULL) {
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

#define RKSTUDIO_CHECK_LIB_LOADED(ret)                      \
    do {                                                    \
        rc_s32 loaded_ret = check_rkstudio_lib_loaded();    \
        if (loaded_ret != RC_OK) {                          \
            return ret;                                     \
        }                                                   \
    } while (0)

rc_s32 rc_rkstudio_fade_win_init(FadeWinCoeff *coeff, rc_s32 nWinLen)
{
    RKSTUDIO_CHECK_LIB_LOADED(RC_ERR_NOT_READY);

    return g_api->fade_win_init(coeff, nWinLen);
}

rc_s32 rc_rkstudio_fade_win_destroy(FadeWinCoeff *coeff)
{
    RKSTUDIO_CHECK_LIB_LOADED(RC_ERR_NOT_READY);

    return g_api->fade_win_destroy(coeff);
}

BlockPro *rc_rkstudio_graph_init(
        rc_s32 rate, rc_s32 bits, rc_s32 nBlockSize,
        FadeWinCoeff *coeff, rc_u32 toolVersion)
{
    RKSTUDIO_CHECK_LIB_LOADED(NULL);

    return g_api->graph_init(rate, bits, nBlockSize, coeff, toolVersion);
}

rc_s32 rc_rkstudio_graph_destroy(BlockPro *graph)
{
    RKSTUDIO_CHECK_LIB_LOADED(RC_ERR_NOT_READY);

    g_api->graph_destroy(graph);

    return RC_OK;
}

rc_s32 rc_rkstudio_algo_register(RkStudioFunc *func)
{
    RKSTUDIO_CHECK_LIB_LOADED(RC_ERR_NOT_READY);

    return g_api->algo_register(func);
}

rc_s32 rc_rkstudio_algo_get_size(BlockAlgo *algo)
{
    RKSTUDIO_CHECK_LIB_LOADED(RC_ERR_NOT_READY);

    return g_api->algo_get_size(algo);
}

BlockAlgo *rc_rkstudio_init_own(BlockPro *graph, rc_s32 inPin, rc_s32 outPin,
                                rc_s32 algoType, void *param, rc_s32 paramSize)
{
    RKSTUDIO_CHECK_LIB_LOADED(NULL);

    return g_api->init_own(graph, inPin, outPin, algoType, param, paramSize);
}

rc_s32 rc_rkstudio_destroy_own(BlockAlgo *algo)
{
    RKSTUDIO_CHECK_LIB_LOADED(RC_ERR_NOT_READY);

    return g_api->destroy_own(algo);
}

rc_s32 rc_rkstudio_init(BlockAlgo *algo)
{
    RKSTUDIO_CHECK_LIB_LOADED(RC_ERR_NOT_READY);

    return g_api->init(algo);
}

rc_s32 rc_rkstudio_destroy(BlockAlgo *algo)
{
    RKSTUDIO_CHECK_LIB_LOADED(RC_ERR_NOT_READY);

     return g_api->destroy(algo);
}

rc_s32 rc_rkstudio_set(BlockAlgo *algo, void *param, rc_u32 offset, rc_u32 size)
{
    RKSTUDIO_CHECK_LIB_LOADED(RC_ERR_NOT_READY);

    return g_api->set(algo, param, offset, size);
}

rc_s32 rc_rkstudio_get(BlockAlgo *algo, void *param, rc_u32 offset, rc_u32 *size)
{
    RKSTUDIO_CHECK_LIB_LOADED(RC_ERR_NOT_READY);

    return g_api->get(algo, param, offset, size);
}

rc_s32 rc_rkstudio_process(BlockAlgo *algo, rc_float **in, rc_float **out)
{
    RKSTUDIO_CHECK_LIB_LOADED(RC_ERR_NOT_READY);

    return g_api->process(algo, in, out);
}

rc_s32 rc_rkstudio_deinterlace(
        rc_u8 *in, rc_float **out, rc_s32 chn, rc_s32 nBlockSize, rc_s32 bits)
{
    RKSTUDIO_CHECK_LIB_LOADED(RC_ERR_NOT_READY);

    return g_api->deinterlace(in, out, chn, nBlockSize, bits);
}

rc_s32 rc_rkstudio_interlace(
        rc_float **in, rc_u8 *out, rc_s32 chn, rc_s32 nBlockSize, rc_s32 bits)
{
    RKSTUDIO_CHECK_LIB_LOADED(RC_ERR_NOT_READY);

    return g_api->interlace(in, out, chn, nBlockSize, bits);
}
