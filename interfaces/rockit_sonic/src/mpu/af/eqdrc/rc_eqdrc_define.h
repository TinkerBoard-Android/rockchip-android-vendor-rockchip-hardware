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

 #ifndef _RK_EQ_DRC_HEAD_
 #define _RK_EQ_DRC_HEAD_

 void *AudioPost_Init(float *pfPara, int swFrmLen);
 void  AudioPost_Process(void *st_ptr_, short *pfIn, short *pfOut,
                         short shwChannelNum, int swFrmLen);
 void  AudioPost_Destroy(void *st_ptr_);
 void  AudioPost_SetPara(void *st_ptr_, float *pfPara, int swFrmLen);
 void  AudioPost_GetPara(void *st_ptr_, float *pfPara);

 #endif  // _RK_EQ_DRC_HEAD_
