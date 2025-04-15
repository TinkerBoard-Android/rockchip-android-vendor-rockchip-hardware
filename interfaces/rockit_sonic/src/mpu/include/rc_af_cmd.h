/*
 * Copyright (C) 2025 Rockchip Electronics Co., Ltd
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
#ifndef _INCLUDE_RC_AF_CMD_H__
#define _INCLUDE_RC_AF_CMD_H__

enum rc_af_cmd {
    /** RC_AF_TYPE_VOCAL */
    RC_AF_CMD_VOCAL_GET_ATTR,
    RC_AF_CMD_VOCAL_SET_ATTR,

    RC_AF_CMD_STUDIO_CB_PARAM,

    RC_AF_CMD_RHYTHM_QUERY_RESULT,

    RC_AF_CMD_BUTT,
};

#endif  // _INCLUDE_RC_AF_CMD_H__
