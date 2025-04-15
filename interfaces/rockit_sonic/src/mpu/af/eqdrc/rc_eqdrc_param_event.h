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
 */
#ifndef _RK_AUDIO_EQ_DRC_PARAM_EVENT_HEAD_
#define _RK_AUDIO_EQ_DRC_PARAM_EVENT_HEAD_

#include <pthread.h>

typedef int (*notify_callback)(void *ctx, char *uri);

struct rc_eqdrc_notify_ctx {
    int fd;
    int wd;
    int running;
    int thread_status;
    pthread_t notify_thread;
    char lib_name[128];

    notify_callback callback_func;
    void *callback_ctx;
};

struct rc_eqdrc_notify_ctx *rc_eqdrc_start_notify(char *name, void *callback, void *callback_ctx);
int rc_eqdrc_stop_notify(struct rc_eqdrc_notify_ctx *notify);

#endif  // _RK_AUDIO_EQ_DRC_PARAM_EVENT_HEAD_
