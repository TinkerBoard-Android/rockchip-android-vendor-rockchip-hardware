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
 *
 * rimon.xu@rock-chips.com
 */
#define LOG_TAG "rkstudio_server"

#include <pthread.h>
#include <dlfcn.h>

#include "rk_studio_server.h"
#include "rc_log.h"
#include "rc_type.h"
#include "rc_malloc.h"
#include "rc_errno.h"

#define LIB_RKSTUDIO_TUNNING_NAME   "librkstudio_tuning.so"

typedef int (*fn_rkstudio_init_tuning)(core_ipc_cb cb);
typedef int (*fn_rkstudio_deinit_tuning)(void);

struct rc_studio_tun_func {
    fn_rkstudio_init_tuning    init;
    fn_rkstudio_deinit_tuning  deinit;
};

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static void *g_lib_handle = NULL;
static struct rc_studio_tun_func *g_api = NULL;

static rc_s32 check_rkstudio_tun_lib_loaded(void)
{
    pthread_mutex_lock(&g_lock);

    if (g_api) {
        pthread_mutex_unlock(&g_lock);
        return RC_OK;
    }

    g_lib_handle = dlopen(LIB_RKSTUDIO_TUNNING_NAME, RTLD_LAZY);
    if (g_lib_handle == NULL) {
        RC_LOGE("load %s fail, error %s", LIB_RKSTUDIO_TUNNING_NAME, dlerror());
        return -1;
    }

    g_api = (struct rc_studio_tun_func *)rc_calloc(sizeof(struct rc_studio_tun_func));
    g_api->init = (fn_rkstudio_init_tuning)dlsym(g_lib_handle, "init_tuning");
    g_api->deinit = (fn_rkstudio_deinit_tuning)dlsym(g_lib_handle, "deinit_tuning");

    if (g_api->init == NULL || g_api->deinit == NULL) {
        RC_LOGE("failed to dlopen, error: %s", dlerror());
        goto __FAILED;
    }

    RC_LOGI("success to load rkstudio tunning lib.");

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

#define RKSTUDIO_TUN_CHECK_LIB_LOADED(ret)                   \
    do {                                                     \
        rc_s32 loaded_ret = check_rkstudio_tun_lib_loaded(); \
        if (loaded_ret != RC_OK) {                           \
            return ret;                                      \
        }                                                    \
    } while (0)

rc_s32 rc_rkstudio_tun_init(core_ipc_cb cb)
{
    RKSTUDIO_TUN_CHECK_LIB_LOADED(RC_ERR_NOT_READY);

    RC_LOGI("%s: init rkstudio tunning.", __FUNCTION__);

    return g_api->init(cb);
}

rc_s32 rc_rkstudio_tun_deinit(void)
{
    RKSTUDIO_TUN_CHECK_LIB_LOADED(RC_ERR_NOT_READY);

    return g_api->deinit();
}
