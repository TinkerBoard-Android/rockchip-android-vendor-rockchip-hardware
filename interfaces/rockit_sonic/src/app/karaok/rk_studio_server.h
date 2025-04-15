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

#ifndef __APP_RK_STUDIO_SERVER_H_
#define __APP_RK_STUDIO_SERVER_H_

#include "rc_type.h"

typedef int (*core_ipc_cb)(rc_u32 dst_id, rc_u32 msg_id, void *data, rc_u32 len);

rc_s32 rc_rkstudio_tun_init(core_ipc_cb cb);
rc_s32 rc_rkstudio_tun_deinit(void);

#endif  // __APP_RK_STUDIO_SERVER_H_
