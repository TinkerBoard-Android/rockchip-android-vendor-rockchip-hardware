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
#ifndef __RKSTUDIO_RKSTUDIO_TUN_COMM_H_
#define __RKSTUDIO_RKSTUDIO_TUN_COMM_H_

#include <stdint.h>

#include "rkstudio_common.h"

struct rkst_param_list {
    uint32_t cmd;
    void *data;
    uint32_t data_size;
    uint32_t addr;
    uint32_t read_type;

    int result;
};

struct rkst_param {
    int cnt;
    struct rkst_param_list list[MAX_CMD];
    uint8_t *aligned_buffers; // aligned buffers for param data
};

#endif  // __RKSTUDIO_RKSTUDIO_TUN_COMM_H_
