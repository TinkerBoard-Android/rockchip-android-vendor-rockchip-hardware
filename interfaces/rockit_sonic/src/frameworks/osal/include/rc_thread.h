// SPDX-License-Identifier: GPL-2.0
/*
 * OSAL thread function header
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __OSAL_INCLUDE_RC_THREAD_H__
#define __OSAL_INCLUDE_RC_THREAD_H__

#include "rc_type.h"

#define RC_THREAD_ONCE_INIT { 0 }

enum rc_thread_sched {
    RC_SCHED_OTHER,
    RC_SCHED_FIFO,
    RC_SCHED_RR,
    RC_SCHED_BUTT
};

typedef rc_u32 thread_once_t;

struct rc_thread {
    void *thread;
};

struct rc_thread_attr {
    enum rc_thread_sched sched;
    rc_s32 priority;
    /**
     * @note Request to configure attr before calling start
     * @details The following are optional configurations. If there
     * is no configuration, it needs to be set to 0. Currently, only
     * RTT systems support the following configurations.
     */
    rc_u32 stack_size;
    rc_u32 time_slice;
};

/**
 * @brief Initialize a thread
 *
 * @details The thread context should be destroyed using rc_thread_deinit when
 *  it is no longer needed to prevent resource leaks.
 *
 * @param thread: Pointer to the thread
 * @param sched: A pointer to the thread function that the new thread will execute
 * @param opaque: An optional pointer that will be passed to the thread function
 * @param name: An optional name for the thread
 * @return Return code indicating success or failure
 *  - 0: Success (thread attributes retrieved successfully)
 *  - An error code if there are any specific failure conditions
 */
rc_s32 rc_thread_init(struct rc_thread *thread, schedfunc_t sched,
                      void *opaque, const char *name);

/**
 * @brief Deinitialize the thread
 *
 * @details This function deallocates resources associated with the specified
 *  thread, and the thread should not be used after destruction.
 *
 * @param thread: Pointer to a handle of the thread to be deinitialized
 */
void rc_thread_deinit(struct rc_thread *thread);

/**
 * @brief Start a thread
 *
 * @details This function starts the specified thread, allowing it to execute the
 *  associated thread function. The thread must have been previously inited using
 *  rc_thread_init.
 *
 * @param thread: Pointer to the thread that you want to start
 * @return Return code indicating success or failure
 *  - 0: Success (thread started successfully)
 *  - An error code if there are any specific failure conditions
 */
rc_s32 rc_thread_start(struct rc_thread *thread);

/**
 * @brief Stop a thread
 *
 * @param thread: Pointer to the thread that you want to stop
 * @return Return code indicating success or failure
 *  - 0: Success (thread stopped or stop request issued successfully)
 *  - An error code if there are any specific failure conditions
 */
rc_s32 rc_thread_stop(struct rc_thread *thread);

/**
 * @brief Get the attributes of a thread
 *
 * @details This function retrieves the attributes of a specified thread
 *
 * @param thread: Pointer to handle to the thread whose attributes are to be retrieved
 * @param[out] attr: Pointer to a structure where the thread attributes will be stored
 * @return Return code indicating success or failure
 *  - 0: Success (thread attributes retrieved successfully)
 *  - An error code if there are any specific failure conditions
 */
rc_s32 rc_thread_get_attr(struct rc_thread *thread, struct rc_thread_attr *attr);

/**
 * @brief Set the attributes of a thread
 *
 * @details This function sets the attributes of a specified thread. The attributes
 *  need to be acquired before they are set to ensure that the parameters are correctly
 *  configured.
 *
 * @param thread: Pointer to handle to the thread whose attributes are to be set
 * @param attr: A pointer to a structure containing the thread attributes to be set
 * @return Return code indicating success or failure
 *  - 0: Success (thread attributes set successfully)
 *  - An error code if there are any specific failure conditions
 */
rc_s32 rc_thread_set_attr(struct rc_thread *thread, const struct rc_thread_attr *attr);

/**
 * @brief Bind a thread to specific CPU cores
 *
 * @details This function binds a thread to one or more specified CPU cores
 *
 * @param thread: Pointer to handle to the thread whose attributes are to be set
 * @param cpus: An array of CPU core IDs to which the thread should be bound
 * @param size: The size of the 'cpus' array
 * @return Return code indicating success or failure
 *  - 0: Success (thread bound to CPU cores successfully)
 *  - An error code if there are any specific failure conditions
 */
rc_s32 rc_thread_bind_cpus(struct rc_thread *thread, rc_s32 *cpus, rc_u32 size);

/**
 * @brief Execute a function once for a given thread
 *
 * @details This function executes a specific function once for a given thread
 * @note This function must be initialized using RC_THREAD_ONCE_INIT and does not
 *  require rc_thread_init/deinit.
 *
 * @param thread Pointer to the thread on which the function should be executed
 * @param run Pointer to the function to be executed
 * @return Return code indicating success or failure
 *  - 0: Success (function executed successfully)
 *  - An error code if there are any specific failure conditions
 */
rc_s32 rc_thread_once(struct rc_thread *thread, void (*run)(void));

/**
 * @brief Get the identifier of the current thread
 *
 * @details This function returns an identifier of the current thread
 *
 * @return Identifier of the current thread
 */
rc_s32 rc_thread_self(void);

#endif  // __OSAL_INCLUDE_RC_THREAD_H__
