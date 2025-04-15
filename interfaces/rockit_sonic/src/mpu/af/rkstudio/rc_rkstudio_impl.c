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
#define LOG_TAG "rc_rkstudio_impl"

#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#include "rc_rkstudio_impl.h"

#include "rc_audio.h"
#include "rc_type.h"
#include "rc_malloc.h"
#include "rc_common.h"
#include "rc_time.h"
#include "rc_log.h"
#include "rc_errno.h"
#include "rc_allocator.h"
#include "rc_audio_frame.h"
#include "rkstudio_common.h"
#include "rkstudio_tun_comm.h"

#define RKSTUDIO_DEBUG_FILE_DETECT_CNT 500
#define RKSTUDIO_DEAFULT_FRAMES        512

static rc_s32 rkstudio_image_param_init(ImgHeadSt *st, char *param_buffer)
{
    AlgoImgSt *param_module;
    AlgoImgSt *cur_module;
    char *cur_param_ptr;
    rc_u32 i = 0;

    RC_LOGD("id=%d, type=%d, cnt=%d", st->id, st->type, st->cnt);

    memcpy(st, param_buffer, sizeof(ImgHeadSt) - sizeof(AlgoImgSt *));
    if (st->cnt == 0) {
        RC_LOGE("module cnt is 0!");
        return RC_ERR_ILLEGAL_PARAM;
    }

    st->moduleSt = (AlgoImgSt *)rc_calloc(st->cnt * sizeof(AlgoImgSt));
    param_buffer = param_buffer + sizeof(ImgHeadSt) - sizeof(AlgoImgSt *);
    param_module = st->moduleSt;
    for (i = 0; i < st->cnt; i++, param_module++) {
        cur_module = (AlgoImgSt *)param_buffer;
        memcpy(param_module, param_buffer, sizeof(AlgoImgSt));
        cur_param_ptr = param_buffer + rc_offsetof(AlgoImgSt, inputFrom);
        if (cur_module->inChannels) {
            param_module->inputFrom = (rc_s16 *)cur_param_ptr;
            cur_param_ptr += 2 * sizeof(rc_s16) * cur_module->inChannels;
        } else {
            param_module->inputFrom = NULL;
        }
        if (cur_module->outChannels) {
            param_module->outputTo = (rc_s16 *)cur_param_ptr;
            cur_param_ptr += 2 * sizeof(rc_s16) * cur_module->outChannels;
        } else {
            param_module->outputTo = NULL;
        }
        if (cur_module->paramSize)
            param_module->param = (float *)cur_param_ptr;
        else
            param_module->param = NULL;

        RC_LOGD("moduleSize=%d, paramSize=%d, moduleId=%d",
                param_module->moduleSize, param_module->paramSize, param_module->moduleId);
        RC_LOGD("moduleType=0x%x, inChannels=%d, outChannels=%d",
                param_module->moduleType, param_module->inChannels, param_module->outChannels);

         param_buffer += cur_module->moduleSize;
    }

    return RC_OK;
}

static rc_s32 rkstudio_image_param_deinit(ImgHeadSt *st)
{
    if (st == NULL || st->moduleSt == NULL)
        return RC_ERR_NULL_PTR;

    free(st->moduleSt);
    st->cnt = 0;

    return RC_OK;
}

static rc_s32 rkstudio_algo_memory_deinit(struct rc_rkstudio_ctx *ctx)
{
    rc_safe_free(ctx->algo.chan_ptr);
    rc_safe_free(ctx->algo.param_ptr);
    rc_safe_free(ctx->algo.algo_info);
    rc_safe_free(ctx->algo.core_ptr);

    ctx->algo.algo_cnt = 0;
    ctx->algo.in_chn = 0;
    ctx->algo.out_chn = 0;

    return rc_rkstudio_graph_destroy(ctx->graph);
}

static rc_s32 rkstudio_algo_memory_init(struct rc_rkstudio_ctx *ctx, ImgHeadSt *st)
{
    rc_s32 i, j, in_chns, out_chns, method_class, module_type;
    rc_s32 param_size = 0, chn_size = 0, mem_size = 0, core_size = 0;
    rc_s32 module_num = st->cnt;
    rc_s16 *input_from = NULL;
    AlgoImgSt *cur_param_module = st->moduleSt;
    rc_s32 frame_size = ctx->frames;
    struct rc_rkstudio_algo *algo = &ctx->algo;
    void *core_ptr = NULL;
    rc_s32 ret = RC_OK;

    for (i = 0; i < module_num; i++, cur_param_module++) {
        module_type = cur_param_module->moduleType;
        method_class = module_type & 0xff00;
        in_chns = cur_param_module->inChannels;
        out_chns = cur_param_module->outChannels;
        mem_size = RKST_ALIGN_UP((in_chns + out_chns) * sizeof(rc_float *));

        if ((method_class == EN_SOURCE && module_type != EN_SOURCE_VCO) || method_class == EN_IN)
            mem_size += (out_chns) * sizeof(rc_float) * frame_size;
        else if (out_chns > in_chns)
            mem_size += (out_chns - in_chns) * sizeof(rc_float) * frame_size;

        chn_size += mem_size;
        param_size += cur_param_module->paramSize;
        // fir need align addr to 4 bytes
        if (module_type == EN_FILTER_FIR ||
            module_type == EN_FILTER_RESAMPLE_UP ||
            module_type == EN_FILTER_RESAMPLE_DOWN)
            param_size += sizeof(rc_float);
    }

    ctx->graph = rc_rkstudio_graph_init(ctx->sample_rate, ctx->bits, ctx->frames,
                                        &ctx->fade_win_coeff, ctx->tool_version);
    if (ctx->graph == NULL) {
        RC_LOGE("rkstudio memory init graph init failed");
        return RC_ERR_NULL_PTR;
    }

    algo->algo_cnt = module_num;
    // NOTE: chnPtr addr must aligned to RKST_ALIGN, rk2118's calloc have aligned to 8.
    algo->chan_ptr = rc_calloc(rc_align(chn_size, RKST_ALIGN));
    if (algo->chan_ptr  == NULL) {
        RC_LOGE("rkstudio memory init channel alloc failed");
        ret = RC_ERR_NOMEM;
        goto __FAILED;
    }

    if (((rc_u64)algo->chan_ptr) % RKST_ALIGN != 0) {
        RC_LOGE("channel addr %p is not align to %d", algo->chan_ptr, RKST_ALIGN);
        ret = RC_ERR_INVALID_DATA;
        goto __FAILED;
    }

    algo->algo_info = (AlgoInfoSt *)rc_calloc(sizeof(AlgoInfoSt) * module_num);

    if (param_size > 0)
        algo->param_ptr = rc_calloc(param_size);

    if (algo->chan_ptr == NULL || algo->algo_info == NULL ||
        (algo->param_ptr == NULL && param_size > 0)) {
        RC_LOGE("rkstudio memory init memory alloc failed");
        ret = RC_ERR_NOMEM;
        goto __FAILED;
    }

    char *chan_ptr = (char *)algo->chan_ptr;
    char *param_ptr = (char *)algo->param_ptr;
    AlgoInfoSt *cur_algo_info = algo->algo_info;
    BlockAlgo *cur_algo_st = NULL;

    cur_param_module = st->moduleSt;

    for (i = 0; i < module_num; i++, cur_algo_info++, cur_param_module++) {
        input_from = cur_param_module->inputFrom;
        module_type = cur_param_module->moduleType;
        method_class = 0xff00 & module_type;
        in_chns = cur_param_module->inChannels;
        out_chns = cur_param_module->outChannels;

        cur_algo_st = &cur_algo_info->algoSt;
        cur_algo_st->nInputs = in_chns;
        cur_algo_st->nOutputs = out_chns;
        cur_algo_st->pBlockPro = ctx->graph;
        cur_algo_st->methodType = module_type;

        if ((module_type == EN_FILTER_FIR ||
             module_type == EN_FILTER_RESAMPLE_UP ||
             module_type == EN_FILTER_RESAMPLE_DOWN)
            && (((size_t)param_ptr & 7) == 0)) {
            // align to 8 byte change to 4 byte
            param_ptr += sizeof(rc_float);
        }

        if (cur_param_module->paramSize > 0) {
            cur_algo_st->pParam = (rc_float *)param_ptr;
            cur_algo_st->nParamSize = cur_param_module->paramSize;

            memcpy(cur_algo_st->pParam, cur_param_module->param, cur_algo_st->nParamSize);
            param_ptr += cur_algo_st->nParamSize;
        }

        cur_algo_info->custom_id = cur_param_module->customId;
        cur_algo_info->flag0 = cur_param_module->flag0;

        cur_param_module->flag0 = rc_rkstudio_algo_get_size(cur_algo_st);
        core_size += cur_param_module->flag0;

        if (in_chns) {
            cur_algo_info->data_in = (rc_float **)chan_ptr;
            chan_ptr += in_chns * sizeof(rc_float *);
        }
        if (out_chns) {
            cur_algo_info->data_out = (rc_float **)chan_ptr;
            chan_ptr += out_chns * sizeof(rc_float *);
        }

        chan_ptr = (char *)RKST_ALIGN_UP((size_t)chan_ptr);
        if ((method_class == EN_SOURCE && module_type != EN_SOURCE_VCO) || method_class == EN_IN) {
            for (j = 0; j < out_chns; j++) {
                cur_algo_info->data_out[j] = (rc_float *)chan_ptr;
                chan_ptr += sizeof(rc_float) * frame_size;
            }

            if (cur_param_module->moduleType == EN_IN_AUDIO_INPUT) {
                algo->in_chn = out_chns;
                algo->input = cur_algo_info->data_out;
            }

            continue;
        }

        for (j = 0; j < in_chns; j++) {
            rc_s32 module_id = input_from[2 * j];
            rc_s32 channel = input_from[2 * j + 1];

            cur_algo_info->data_in[j] = algo->algo_info[module_id].data_out[channel];
        }

        if (method_class == EN_OUT) {
            if (cur_param_module->moduleType == EN_OUT_AUDIO_OUTPUT) {
                algo->out_chn = in_chns;
                algo->output = cur_algo_info->data_in;
            }

            continue;
        }

        // out <= in
        if (out_chns <= in_chns) {
            rc_s32 chan_off = 0;

            // avoid control signal
            if (module_type == EN_BASIC_GAIN_SLEW_DOUBLE_EXT || module_type == EN_VC_GAINENVELOPE)
                chan_off = in_chns - out_chns;
            for (j = 0; j < out_chns; j++)
                cur_algo_info->data_out[j] = cur_algo_info->data_in[j + chan_off];
        } else {
            // out > in
            for (j = 0; j < in_chns; j++)
                cur_algo_info->data_out[j] = cur_algo_info->data_in[j];
            for (; j < out_chns; j++) {
                cur_algo_info->data_out[j] = (rc_float *)chan_ptr;
                chan_ptr += sizeof(rc_float) * frame_size;
            }
        }
    }
    if (core_size <= 0)
        return RC_OK;

    algo->core_ptr = rc_calloc(core_size);
    if (algo->core_ptr == NULL) {
        RC_LOGE("rkstudio memory init memory alloc failed");
        ret = RC_ERR_NOMEM;
        goto __FAILED;
    }

    core_ptr = algo->core_ptr;
    cur_param_module = st->moduleSt;
    cur_algo_info = algo->algo_info;
    for (i = 0; i < module_num; i++, cur_algo_info++, cur_param_module++) {
        if (cur_param_module->flag0) {
            cur_algo_info->algoSt.pAlgoCore = core_ptr;
            core_ptr = (char *)core_ptr + cur_param_module->flag0;
        }
    }

    return RC_OK;
__FAILED:
    rkstudio_algo_memory_deinit(ctx);

    return ret;
}

static rc_s32 rkstudio_create_algo_pipeline(struct rc_rkstudio_ctx *ctx, ImgHeadSt *st)
{
    rc_s32 ret = RC_OK;
    rc_s32 module_type;
    AlgoInfoSt *cur_algo_info;
    rc_u32 i = 0;

    ret = rkstudio_algo_memory_init(ctx, st);
    if (ret != RC_OK) {
        RC_LOGE("rkstudio_algo_memory_init failed");
        return ret;
    }

    RC_LOGD("algo_cnt=%d, in_chn=%d, out_chn=%d",
            ctx->algo.algo_cnt, ctx->algo.in_chn, ctx->algo.out_chn);

    cur_algo_info = ctx->algo.algo_info;
    for (i = 0; i < st->cnt; i++, cur_algo_info++) {
        module_type = cur_algo_info->algoSt.methodType;

        RC_LOGD("rkstudio init i=%d, module_type=0x%x, inChannels=%d, outChannels=%d",
                 i, module_type, cur_algo_info->algoSt.nInputs,
                 cur_algo_info->algoSt.nOutputs);

        ret = rc_rkstudio_init(&cur_algo_info->algoSt);
        if (ret != 0) {
            RC_LOGE("i=%d(module_type:0x%x), init fail:%d", i, module_type, ret);
            return ret;
        }
    }

    return ret;
}

static rc_s32 rkstudio_destroy_algo_pipeline(struct rc_rkstudio_ctx *ctx)
{
    AlgoInfoSt *cur_algo_info;
    BlockAlgo *cur_algo_st;
    rc_s32 ret = RC_OK;

    if (ctx->algo.algo_info == NULL || ctx->algo.algo_cnt <= 0)
        return RC_ERR_BUSY;

    for (rc_u32 i = 0; i < ctx->algo.algo_cnt; i++) {
        cur_algo_info = &ctx->algo.algo_info[i];
        if (!cur_algo_info)
            continue;
        cur_algo_st = &cur_algo_info->algoSt;

        ret = rc_rkstudio_destroy(cur_algo_st);
        if (ret != 0) {
            RC_LOGE("i=%d(module_type:0x%x), init fail:%d",
                    i, cur_algo_info->algoSt.methodType, ret);
            continue;
        }
    }

    return rkstudio_algo_memory_deinit(ctx);
}

static rc_s32 rkstudio_algo_process(struct rc_rkstudio_ctx *ctx)
{
    AlgoInfoSt *algo_info = ctx->algo.algo_info;
    rc_s32 frame_size = ctx->frames;
    rc_s32 i;
    rc_s32 ret = 0;
    BlockAlgo *algo_st;
    rc_float **data_in;
    rc_float **data_out;

    if (ctx->algo.bypass) {
        rc_s32 chn = 0;
        rc_s32 min_chn = rc_min(ctx->algo.in_chn, ctx->algo.out_chn);

        for (; chn < min_chn; chn++)
            memcpy(ctx->algo.output[chn], ctx->algo.input[chn], frame_size * sizeof(rc_float));

        for (; chn < ctx->algo.out_chn; chn++)
            memset(ctx->algo.output[chn], 0, frame_size * sizeof(rc_float));

        return RC_OK;
    }

    for (i = 0; i < ctx->algo.algo_cnt; i++, algo_info++) {
        algo_st = &algo_info->algoSt;
        data_in = algo_info->data_in;
        data_out = algo_info->data_out;

        if (RKSTUDIO_FLAG_GET(algo_info, FLAG_BYPASS_FLAG)) {
            for (rc_s32 c = algo_st->nInputs; c < algo_st->nOutputs; c++)
                memset(algo_info->data_out[c], 0, sizeof(rc_float) * frame_size);
            continue;
        }

        ret = rc_rkstudio_process(algo_st, data_in, data_out);
        if (ret != 0)
            RC_LOGE("i=%d(type:0x%x) error, ret=%d", i, algo_st->methodType, ret);
    }

    return RC_OK;
}

static void *rkstudio_load_rkstudio_config(
        struct rc_rkstudio_ctx *ctx, const char *uri, void *param)
{
    char *cur_param_ptr = NULL;
    char *param_buf = NULL;
    FILE *cfg_file = NULL;
    ParamHeadSt *param_st = NULL;
    rc_s32 length = 0;
    rc_s32 real_head_size = 0;
    rc_s32 find_core = 0;

    cfg_file = fopen(uri, "rb");
    if (cfg_file == NULL) {
        RC_LOGE("cfg file not exist!");
        return NULL;
    }

    fseek(cfg_file, 0, SEEK_END);
    length = ftell(cfg_file);
    fseek(cfg_file, 0, SEEK_SET);

    param_buf = (char *)rc_calloc(length);
    fread(param_buf, 1, length, cfg_file);
    fclose(cfg_file);
    cfg_file = NULL;

    real_head_size = sizeof(ParamHeadSt) - MAX_IMAGE * sizeof(rc_u32 *);
    cur_param_ptr = param_buf + real_head_size;

    param_st = (ParamHeadSt *)param;
    memcpy(param_st, param_buf, real_head_size);

    if (param_st->head != 0x524B5354) {
        RC_LOGE("The head is error=0x%x", param_st->head);
        goto __FREE;
    }

    RC_LOGD("rkstudio config chip=%d, version=V%d.02%d",
             param_st->chip >> 8, param_st->version0, param_st->version1);

    if (param_st->img_cnt <= 0) {
        RC_LOGE("The module number is error=%d", param_st->img_cnt);
        goto __FREE;
    }

    ctx->tool_version = (param_st->version0 << 16) | param_st->version1;

    for (rc_s32 i = 0; i < param_st->img_cnt; i++) {
        long *ptr = NULL;

        param_st->img_ptr[i] = (rc_u32 *)cur_param_ptr;
        cur_param_ptr += param_st->img_size[i];
        ptr = (long *)param_st->img_ptr[i];

        RC_LOGD("img_%02d, core=%d, size=%d, ptr=%p",
                i, param_st->img_core[i], param_st->img_size[i], param_st->img_ptr[i]);
        RC_LOGD("img, id=%x, type=%x, cnt=%x",
                *((rc_s32 *)ptr), *((rc_s32 *)ptr + 1), *((rc_s32 *)ptr + 2));
        if (param_st->img_core[i] == ctx->need_core_id)
            find_core = 1;

        if (cur_param_ptr > param_buf + length)
            break;
    }

    if (!find_core) {
        RC_LOGD("Can't find core=%d, force use core 0.", ctx->need_core_id);
        ctx->real_core_id = 0;
    } else {
        ctx->real_core_id = ctx->need_core_id;
    }

    return param_buf;

__FREE:
    rc_safe_free(param_buf);
    return NULL;
}

static rc_s32 rkstudio_create_pipeline(struct rc_rkstudio_ctx *ctx)
{
    rc_s32 i = 0;

    for (i = 0; i < ctx->param_st.img_cnt; i++) {
        IMG_TYPE img_type = (IMG_TYPE) *(ctx->param_st.img_ptr[i] + 1);

        if (img_type == IMG_ALGO && ctx->param_st.img_core[i] == ctx->real_core_id) {
            ImgHeadSt param_head;

            memset(&param_head, 0, sizeof(ImgHeadSt));
            rkstudio_image_param_init(&param_head, (char *)ctx->param_st.img_ptr[i]);
            rkstudio_create_algo_pipeline(ctx, &param_head);
            rkstudio_image_param_deinit(&param_head);
            break;
        }
    }
    if (ctx->algo.algo_info == NULL) {
        RC_LOGE("There have't algo image");
        return RC_ERR_BUSY;
    }

    return RC_OK;
}

static struct rc_aframe *rkstudio_buffer_alloc(rc_s32 size)
{
    struct rc_aframe *frame = NULL;
    struct rc_memory *mem = NULL;
    struct rc_alloc_cfg cfg;

    mem = rc_memory_create();
    if (!mem)
        return NULL;

    memset(&cfg, 0, sizeof(cfg));
    cfg.size = size;
    if (rc_allocator_alloc(rc_allocator_get(RC_ALLOC_TYPE_MALLOC), &cfg, mem)) {
        rc_memory_unref(mem);
        return NULL;
    }

    frame = rc_aframe_create(mem);

    return frame;
}

static rc_s32 rkstudio_prepare_datas(
        struct rc_rkstudio_ctx *ctx, struct rc_aframe *src, struct rc_aframe *dst)
{
    rc_u32 data_size  = 0;
    rc_u32 src_offset = 0;
    rc_u32 src_length = 0;
    rc_u8 *src_base   = NULL;
    rc_u8 *src_data   = NULL;
    rc_u8 *dst_base   = NULL;
    rc_u32 dst_length = 0;
    rc_u8 *dst_data   = 0;
    rc_s32 copy_size  = 0;

    if (src == NULL || rc_aframe_get_data(src) == NULL)
        return RC_ERR_NULL_PTR;

    if (dst == NULL || rc_aframe_get_data(dst) == NULL)
        return RC_ERR_NULL_PTR;

    data_size   = ctx->in_size;
    src_base    = (rc_u8 *)rc_aframe_get_data(src);
    src_offset  = rc_aframe_get_offset(src);
    src_length  = rc_aframe_get_length(src);
    src_data    = src_base + src_offset;
    dst_base    = (rc_u8 *)rc_aframe_get_data(dst);
    dst_length  = rc_aframe_get_length(dst);
    dst_data    = dst_base + dst_length;

    /** already cache parts of datas */
    if (dst_length > 0) {
        copy_size = rc_min(src_length, data_size - dst_length);
        memcpy(dst_data, src_data, copy_size);
        rc_aframe_set_offset(dst, 0);
        rc_aframe_set_length(dst, dst_length + copy_size);
        rc_aframe_set_offset(src, src_offset + copy_size);
        rc_aframe_set_length(src, src_length - copy_size);
        rc_aframe_clone_attr(dst, src);
        if (rc_aframe_get_length(dst) < data_size)
            return RC_ERR_NOBUF;
    } else {
        if (src_length < data_size) {
            memcpy(dst_base, src_data, src_length);
            rc_aframe_set_offset(dst, 0);
            rc_aframe_set_length(dst, src_length);
            rc_aframe_set_offset(src, 0);
            rc_aframe_set_length(src, 0);
            rc_aframe_clone_attr(dst, src);
            return RC_ERR_NOBUF;
        }
    }

    return RC_OK;
}

static rc_s32 rkstudio_do_cmd_set_param(
        struct rc_rkstudio_ctx *ctx, struct rc_rkstudio_param *param, rc_s32 id)
{
    rc_s32 ret = RC_OK;
    rc_u32 addr = 0;
    rc_u32 offset = 0;
    rc_u32 data_size = param->cnt * sizeof(rc_float);
    BlockAlgo *algo_st = NULL;

    if (id != -1) {
        offset = param->offset;
    } else {
        addr = param->addr & 0x7ffffff;
        id = addr >> 15;
        offset = addr & 0x7fff;
    }

    if (param->id != ctx->need_core_id) {
        RC_LOGE("core id not match, need=%d, set=%d", ctx->need_core_id, param->id);
        return RC_ERR_UNSUPPORT;
    }

    if (ctx->algo.algo_cnt == 0) {
        RC_LOGE("algoPipeline not create");
        return RC_ERR_UNSUPPORT;
    }

    if (ctx->algo.algo_cnt < id + 1) {
        RC_LOGE("module id is too max, module=%d, algoNum=%d", id, ctx->algo.algo_cnt);
        return RC_ERR_UNSUPPORT;
    }

    algo_st = &ctx->algo.algo_info[id].algoSt;
    RC_LOGD("set param, core=%d, i=%d(methodType:0x%x), off=%d, cnt=%d",
             ctx->need_core_id, id, algo_st->methodType, offset, param->cnt);

    ret = rc_rkstudio_set(algo_st, param->data, offset, data_size);
    if (ret != 0) {
        RC_LOGE("i=%d(methodType:0x%x) set param fail, ret:%d",
                    id, algo_st->methodType, ret);
        return RC_ERR_UNSUPPORT;
    }

    return RC_OK;
}

rc_s32 rkstudio_do_cmd_get_param(
        struct rc_rkstudio_ctx *ctx, struct rc_rkstudio_param *param, rc_s32 id)
{
    rc_u32 addr = 0;
    rc_u32 offset = 0;
    rc_s32 ret = 0;
    rc_u32 data_size = param->cnt * sizeof(rc_float);
    BlockAlgo *algo_st = NULL;

    if (id != -1) {
        offset = param->offset;
    } else {
        addr = param->addr & 0x7ffffff;
        id = addr >> 15;
        offset = addr & 0x7fff;
    }

    if (param->id != ctx->need_core_id) {
        RC_LOGE("core id not match, need=%d, set=%d", ctx->need_core_id, param->id);
        return RC_ERR_UNSUPPORT;
    }

    if (ctx->algo.algo_cnt == 0) {
        RC_LOGE("algoPipeline not create");
        return RC_ERR_UNSUPPORT;
    }

    if (ctx->algo.algo_cnt < id + 1) {
        RC_LOGE("module id is too max, module=%d, algoNum=%d", id, ctx->algo.algo_cnt);
        return RC_ERR_UNSUPPORT;
    }

    algo_st = &ctx->algo.algo_info[id].algoSt;
    RC_LOGD("get param, core=%d, i=%d(methodType:0x%x), off=%d, cnt=%d",
            ctx->need_core_id, id, algo_st->methodType, offset, param->cnt);

    ret = rc_rkstudio_get(algo_st, param->data, offset, &data_size);
    if (ret != 0)
        return RC_ERR_UNSUPPORT;

    return RC_OK;
}

static rc_s32 rkstudio_do_cmd_download_graph(
    struct rc_rkstudio_ctx *ctx, struct rc_rkstudio_param *param)
{
    rc_s32 err = RC_OK;
    IMG_TYPE type = (IMG_TYPE) *((rc_u32 *)param->data + 1);
    rc_u32 cnt = (rc_u32) *((rc_u32 *)param->data + 2);
    ImgHeadSt param_head;

    if (cnt == 0)
        return RC_ERR_UNSUPPORT;

    RC_LOGD("core=%d, download graph, type=%d", ctx->need_core_id, type);
    if (type != IMG_ALGO) {
        RC_LOGE("core=%d, type(%d) is not support!", ctx->need_core_id, type);
        return RC_ERR_UNSUPPORT;
    }

    rc_aframe_unref_safe(ctx->cache_buf);

    rkstudio_destroy_algo_pipeline(ctx);
    memset(&ctx->algo, 0, sizeof(ctx->algo));

    ctx->tool_version = param->addr;
    RC_LOGD("tool_version=%u", ctx->tool_version);

    err = rkstudio_image_param_init(&param_head, (char *)param->data);
    if (err) {
        RC_LOGE("rkstudio_image_param_init failed!");
        return err;
    }

    rkstudio_create_algo_pipeline(ctx, &param_head);
    rkstudio_image_param_deinit(&param_head);

    ctx->in_size = ctx->frames * ctx->algo.in_chn * ctx->bits / 8;
    ctx->out_size = ctx->frames * ctx->algo.out_chn * ctx->bits / 8;
    ctx->cache_buf = rkstudio_buffer_alloc(ctx->in_size);

    return RC_OK;
}

static rc_s32 rkstudio_do_cmd_set_bypass(
    struct rc_rkstudio_ctx *ctx, struct rc_rkstudio_param *param, rc_s32 id)
{
    rc_u32 addr = 0;
    rc_u32 offset = 0;
    rc_s32 flag = 0;
    AlgoInfoSt *algo_st = NULL;

    if (id == -1) {
        addr = param->addr & 0x7ffffff;
        id = addr >> 15;
        offset = addr & 0x7fff;

        if ((param->addr & 0x7ffffff) == 0x7ffffff) {
            if (param->data)
                flag = (rc_s32)(*param->data);
            else
                flag = !ctx->algo.bypass;

            ctx->algo.bypass = flag;
            RC_LOGD("set all bypass=%d", ctx->algo.bypass);
            return RC_OK;
        }
    } else {
        offset = param->offset;
    }

    algo_st = &ctx->algo.algo_info[id];
    if (param->data)
        flag = (rc_s32)(*param->data);
    else
        flag = ~(RKSTUDIO_FLAG_GET(algo_st, FLAG_BYPASS_FLAG));

    flag = flag ? 1 : 0;
    RKSTUDIO_FLAG_SET(algo_st, FLAG_BYPASS_FLAG, flag & 0x01);
    RC_LOGD("module_id=%d, set bypass=%d", id, flag);

    return RC_OK;
}

rc_s32 rc_rkstudio_impl_create(struct rc_rkstudio_ctx **ctx)
{
    struct rc_rkstudio_ctx *rkstudio_ctx = NULL;

    rkstudio_ctx = (struct rc_rkstudio_ctx *)rc_calloc(sizeof(struct rc_rkstudio_ctx));
    if (rkstudio_ctx == NULL) {
        RC_LOGE("memory alloc failed");
        return RC_ERR_NOMEM;
    }

    rc_mutex_init(&rkstudio_ctx->lock);

    *ctx = rkstudio_ctx;

    return RC_OK;
}

rc_s32 rc_rkstudio_impl_destroy(struct rc_rkstudio_ctx **ctx)
{
    struct rc_rkstudio_ctx *rkstudio_ctx = *ctx;

    rc_aframe_unref_safe(rkstudio_ctx->cache_buf);

    rkstudio_destroy_algo_pipeline(rkstudio_ctx);

    if (rkstudio_ctx->fade_win_inited) {
        rc_rkstudio_fade_win_destroy(&rkstudio_ctx->fade_win_coeff);
        rkstudio_ctx->fade_win_inited = 0;
    }

    rc_mutex_deinit(&rkstudio_ctx->lock);
    rc_safe_free(rkstudio_ctx->param_buf);
    rc_safe_free(rkstudio_ctx);
    *ctx = NULL;

    return RC_OK;

}

rc_s32 rc_rkstudio_impl_init(
        struct rc_rkstudio_ctx *ctx, struct rc_audio_rkstudio_attr *attr)
{
    rc_s32 ret = RC_OK;
    rc_s32 bits = 0;

    if (strlen(attr->uri) <= 0) {
        RC_LOGE("cfg file not set!");
        return RC_ERR_BUSY;
    }

    ret = rc_rkstudio_fade_win_init(&ctx->fade_win_coeff, NUM_POINT_FADE);
    if (ret != RC_OK) {
        RC_LOGE("rc_rkstudio_fade_win_init failed");
        return ret;
    }
    ctx->fade_win_inited = 1;
    ctx->need_core_id = attr->core_id;

    RC_LOGD("cfg_uri=%s, core_id=%d", attr->uri, ctx->need_core_id);
    ctx->param_buf = rkstudio_load_rkstudio_config(ctx, attr->uri, &ctx->param_st);
    if (!ctx->param_buf)
        return RC_ERR_BUSY;

    ctx->format = attr->format;
    ctx->frames = attr->frames;
    ctx->sample_rate = attr->sample_rate;
    if (ctx->frames == 0)
        ctx->frames = RKSTUDIO_DEAFULT_FRAMES;

    switch (ctx->format) {
    case RC_AUDIO_SAMPLE_FMT_U8:
        bits = 8;
        break;
    case RC_AUDIO_SAMPLE_FMT_S16:
        bits = 16;
        break;
    case RC_AUDIO_SAMPLE_FMT_S32:
        bits = 32;
        break;
    default:
        RC_LOGD("fmt(%d) not support", ctx->format);
        break;
    }
    if (!bits)
        return RC_ERR_BUSY;
    ctx->bits = bits;

    ret = rkstudio_create_pipeline(ctx);
    if (ret != RC_OK) {
        RC_LOGE("fail to create pipeline.");
        return ret;
    }

    ctx->in_size = ctx->frames * ctx->algo.in_chn * ctx->bits / 8;
    ctx->out_size = ctx->frames * ctx->algo.out_chn * ctx->bits / 8;
    ctx->cache_buf = rkstudio_buffer_alloc(ctx->in_size);

    RC_LOGD("frames=%d, sample_rate=%d, bit=%d", ctx->frames, ctx->sample_rate, ctx->bits);
    RC_LOGD("creat rkstudio filter success.");

    return RC_OK;
}

rc_s32 rc_rkstudio_impl_process(
    struct rc_rkstudio_ctx *ctx, struct rc_aframe *src, struct rc_aframe *dst)
{
    rc_s32 eos = 0;
    rc_s32 ret = RC_OK;
    rc_u8 *src_base = NULL;
    rc_u8 *src_pos = NULL;
    rc_u8 *dst_pos = NULL;
    rc_u32 src_offset = 0;
    rc_u32 src_length = 0;
    struct rc_aframe *cache_buf = NULL;
    struct rc_aframe *src_buf = NULL;

    while (ctx->invoke) {
        /**
         * Wait for invoke, avoid rt thread hold lock long time, invoke thread
         * can't execute. We must use sleep for give up cpu, if we only return
         * in here, rt thread may repeat come here. If filter in combo, it alse
         * need not return err, for no one repeat process this buf.
         */
        rc_time_usleep(100);
    }

    rc_mutex_lock(&ctx->lock);

    cache_buf = ctx->cache_buf;
    if (rc_aframe_get_size(dst) < ctx->out_size)
        rc_aframe_realloc(dst, ctx->out_size);

    eos = rc_aframe_has_flag(src, RC_AFRAME_FLAG_EOS);
    /** TODO: judge error flag by audio frame */
    if (eos) {
        rc_aframe_clone_attr(dst, src);
        rc_aframe_set_offset(dst, 0);
        rc_aframe_set_length(dst, 0);
        rc_aframe_add_flag(dst, RC_AFRAME_FLAG_EOS);

        goto __EXIT;
    }

    ret = rkstudio_prepare_datas(ctx, src, cache_buf);
    if (ret != 0)
        goto __EXIT;

    src_buf = (rc_aframe_get_length(cache_buf) > 0) ? cache_buf : src;
    src_base = (rc_u8 *)rc_aframe_get_data(src_buf);
    src_offset = rc_aframe_get_offset(src_buf);
    src_length = rc_aframe_get_length(src_buf);
    src_pos = src_base + src_offset;
    dst_pos = (rc_u8 *)rc_aframe_get_data(dst);

    rc_rkstudio_deinterlace(src_pos, ctx->algo.input, ctx->algo.in_chn, ctx->frames, ctx->bits);
    rkstudio_algo_process(ctx);
    rc_rkstudio_interlace(ctx->algo.output, dst_pos, ctx->algo.out_chn, ctx->frames, ctx->bits);

    rc_aframe_clone_attr(dst, src);
    rc_aframe_set_offset(dst, 0);
    rc_aframe_set_length(dst, ctx->out_size);
    rc_aframe_set_channels(dst, ctx->algo.out_chn);
    rc_aframe_set_channel_layout(dst, rc_audio_get_default_layout(ctx->algo.out_chn));
    rc_aframe_set_sample_fmt(dst, ctx->format);
    rc_aframe_set_sample_rate(dst, ctx->sample_rate);

    if (src_buf == cache_buf) {
        rc_aframe_set_offset(cache_buf, 0);
        rc_aframe_set_length(cache_buf, 0);
    } else {
        rc_aframe_set_offset(src, src_offset + ctx->in_size);
        rc_aframe_set_length(src, src_length - ctx->in_size);
    }
    if (rc_aframe_get_length(src) == 0)
        rc_aframe_unref(src);

__EXIT:
    rc_mutex_unlock(&ctx->lock);

    return ret;
}

rc_s32 rc_rkstudio_impl_set_cb_param(
        struct rc_rkstudio_ctx *ctx, struct rc_audio_rkstudio_param *param)
{
    int ret = -1;
    struct rkst_param *cfg = (struct rkst_param *)param->data;
    struct rc_rkstudio_param inter_param;

    if(cfg == NULL)
        return -1;

    RC_LOGW("%s: dst_id=%d, msg_id=%d, cnt=%d", __FUNCTION__,
             param->core_id, param->msg_id, cfg->cnt);

    for (int i = 0; i < cfg->cnt; i++) {
        struct rkst_param_list *tunning = &cfg->list[i];

        RC_LOGW("%s: index=%02d, core_id=%d, cmd: %02d, data=%p, size=%d, addr=%u, type=%d",
            __FUNCTION__,  i, param->core_id, tunning->cmd, tunning->data,
            tunning->data_size, tunning->addr, tunning->read_type);

        memset(&inter_param, 0, sizeof(inter_param));
        inter_param.id = param->core_id;
        inter_param.addr = tunning->addr;
        inter_param.cnt = (tunning->data_size) / sizeof(rc_float);
        inter_param.data = (rc_float *)(tunning->data);

        switch (tunning->cmd) {
        case STUDIO_CMD_INIT_IMG: {
            ret = rkstudio_do_cmd_download_graph(ctx, &inter_param);
        } break;
        case STUDIO_CMD_SET_BYPASS: {
            ret = rkstudio_do_cmd_set_bypass(ctx, &inter_param, -1);
        } break;
        case STUDIO_CMD_SET_PARAM: {
            ret = rkstudio_do_cmd_set_param(ctx, &inter_param, -1);
        } break;
         case STUDIO_CMD_GET_PARAM: {
            ret = rkstudio_do_cmd_get_param(ctx, &inter_param, -1);
        } break;
        default:
            break;
        }
    }

    return 0;
}