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
#define LOG_TAG "RKEqDrcNotify"

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/inotify.h>
#include "rc_eqdrc_param_event.h"

#include "rc_malloc.h"
#include "rc_log.h"

int open_notify_fd(void)
{
    int fd;

    fd = inotify_init();
    if (fd < 0)
        RC_LOGE("inotify_init open fd fail");

    return fd;
}

int close_notify_fd(int fd)
{
    if (fd < 0)
        return -1;

    close(fd);
    return 0;
}

int event_check(int fd)
{
    struct timeval seltime;
    fd_set rfds;
    int r;

    seltime.tv_sec = 1;
    seltime.tv_usec = 0;
    FD_ZERO(&rfds);
    FD_SET(fd, &rfds);

    r = select(fd + 1, &rfds, NULL, NULL, &seltime);
    if (r < 0)
        RC_LOGD("select error");

    return r;
}

void do_update(struct rc_eqdrc_notify_ctx *notify)
{
    RC_LOGD("eqdrc do update....");
    if (notify->callback_func != NULL)
        notify->callback_func(notify->callback_ctx, notify->lib_name);
}

void notify_event_handler(struct rc_eqdrc_notify_ctx *notify, struct inotify_event *event)
{
    if (notify->wd == event->wd && (event->mask & IN_CREATE)) {
        RC_LOGD("%s: IN_CREATE", __FUNCTION__);
        return;
    }

    if (notify->wd == event->wd && (event->mask & IN_IGNORED)) {
        RC_LOGD("%s: IN_IGNORED", __FUNCTION__);
        if (inotify_rm_watch(notify->fd, notify->wd))
            RC_LOGE("%s: rm_watch error %d, %s", __FUNCTION__, errno, strerror(errno));

        notify->wd = -1;
        return;
    }

    if (notify->wd == event->wd && (event->mask & IN_MODIFY)) {
        RC_LOGD("%s: IN_MODIFY", __FUNCTION__);
        do_update(notify);
    }
}

int read_events(void *handle, int fd)
{
    char buffer[1024];
    size_t buffer_i, r, event_size;
    struct inotify_event *pevent;
    int count = 0;

    r = read(fd, buffer, 1024);
    if (r <= 0)
        return r;

    buffer_i = 0;
    while (buffer_i < r) {
        pevent = (struct inotify_event *) &buffer[buffer_i];
        event_size =  offsetof(struct inotify_event, name) + pevent->len;
        buffer_i += event_size;
        notify_event_handler(handle, pevent);
        count++;
    }
    return count;
}

int process_inotify_events(struct rc_eqdrc_notify_ctx *notify, int fd)
{
    RC_LOGD("%s: entry", __FUNCTION__);
    while (notify->running) {
        if (notify->wd < 0) {
            notify->wd = inotify_add_watch(notify->fd, notify->lib_name, IN_ALL_EVENTS);
            if (notify->wd >= 0) {
                /** Non-existed -> existed, reparse immediately. */
                do_update(notify);
            }
        }
        if (event_check(fd) > 0)
            read_events(notify, fd);
    }
    RC_LOGD("%s: exit", __FUNCTION__);
    return 0;
}

static void *inotify_threadproc(void *args)
{
    struct rc_eqdrc_notify_ctx *notify = (struct rc_eqdrc_notify_ctx *)args;

    process_inotify_events(notify, notify->fd);
    return NULL;
}

struct rc_eqdrc_notify_ctx *rc_eqdrc_start_notify(
        char *name, void *callback, void *callback_ctx)
{
    struct rc_eqdrc_notify_ctx *notify = NULL;

    if (name == NULL)
        return NULL;

    notify = (struct rc_eqdrc_notify_ctx *)rc_calloc(sizeof(struct rc_eqdrc_notify_ctx));
    if (notify == NULL)
        return NULL;

    snprintf(notify->lib_name, sizeof(notify->lib_name), "%s", name);
    notify->callback_func = callback;
    notify->callback_ctx = callback_ctx;
    notify->running = 1;
    notify->thread_status = -1;
    notify->notify_thread = -1;
    notify->wd = -1;

    notify->fd = open_notify_fd();
    if (notify->fd < 0) {
        rc_free(notify);
        return NULL;
    }

    notify->wd = inotify_add_watch(notify->fd, name, IN_ALL_EVENTS);
    if (notify->wd < 0) {
        RC_LOGE("inotify_add_watch fail %d", errno);
        goto __FAIL;
    } else {
        RC_LOGD("creating notify thread");
        notify->thread_status = pthread_create(&notify->notify_thread, NULL,
                            inotify_threadproc, notify);
        if (notify->thread_status != 0) {
            RC_LOGE("inotify thread is not created.");
            notify->running = 0;
            notify->thread_status = -1;
            goto __FAIL;
        }
    }

    return notify;

__FAIL:
    rc_eqdrc_stop_notify(notify);
    return NULL;
}

int rc_eqdrc_stop_notify(struct rc_eqdrc_notify_ctx *notify)
{
    if (notify == NULL)
        return -1;

    notify->running = 0;
    if (notify->thread_status == 0) {
        if ((pthread_join(notify->notify_thread, NULL)) != 0)
            RC_LOGE("Couldn't cancel buffer thread");
        notify->thread_status = -1;
    }

    if (notify->wd >= 0 && notify->fd >= 0) {
        inotify_rm_watch(notify->fd, notify->wd);
        notify->wd = -1;
    }

    if (notify->fd >= 0) {
        close_notify_fd(notify->fd);
        notify->fd = -1;
    }

    rc_free(notify);
    return 0;
}
