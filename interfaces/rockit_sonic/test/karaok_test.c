/*
 * Copyright 2021 Rockchip Electronics Co. LTD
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
 * author: hh@rock-chips.com
 */
#define LOG_TAG "karaok_test"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include "tinyalsa/asoundlib.h"
#include <utils/Log.h>
#include "rk_karaok.h"

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;
    int ret = 0;
    char *music_buf = NULL;
    FILE *music_file = NULL;
    int frames = 2048;
    int music_byte = 0;
    int music_size = 0;
    struct rk_karaok_strm_param strm_params;
    struct rk_karaok_attr karaok_attr[3];
    int run_cnt = 20000000;

    memset(&karaok_attr, 0, sizeof(karaok_attr));

    music_file = fopen("/data/test/t48_2chn.pcm", "rb");
    if (music_file == NULL) {
        printf("%s:%d open mic file fail\n", __FUNCTION__, __LINE__);
        goto EXIT;
    }

    /** config spk/hdmi(output) */
    memset(&strm_params, 0, sizeof(struct rk_karaok_strm_param));
    strm_params.enable = 1;
    strm_params.use_thread = 1;
    strm_params.card = 0;
    strm_params.device = 0;
    strm_params.cfg.rate = 48000;
    strm_params.cfg.channels = 2;
    strm_params.cfg.format = PCM_FORMAT_S16_LE;
    strm_params.cfg.period_size = 96;
    strm_params.cfg.period_count = 2;
    ret = rk_karaok_stream_start(RK_KARAOK_STREAM_OUTPUT, &strm_params);
    if (ret != 0) {
        printf("rk_karaok_set_param output failed, ret %d\n", ret);
        goto EXIT;
    }

    /** config mic */
    memset(&strm_params, 0, sizeof(struct rk_karaok_strm_param));
    strm_params.enable = 1;
    strm_params.use_thread = 1;
    strm_params.card = 3;
    strm_params.device = 0;
    strm_params.cfg.rate = 48000;
    strm_params.cfg.channels = 2;
    strm_params.cfg.format = PCM_FORMAT_S16_LE;
    strm_params.cfg.period_size = 96;
    strm_params.cfg.period_count = 2;
    ret = rk_karaok_stream_start(RK_KARAOK_STREAM_MIC, &strm_params);
    if (ret != 0) {
        printf("rk_karaok_set_param mic failed, ret %d\n", ret);
        goto EXIT;
    }

    // vocal
    karaok_attr[0].music.volume.vocal_percent = 100;
    karaok_attr[0].music.volume.guitar_percent = 0;
    karaok_attr[0].music.volume.drums_percent = 0;
    karaok_attr[0].music.volume.other_percent = 0;
    // bypass
    karaok_attr[1].music.volume.vocal_percent = 100;
    karaok_attr[1].music.volume.guitar_percent = 100;
    karaok_attr[1].music.volume.drums_percent = 100;
    karaok_attr[1].music.volume.other_percent = 100;
    // music
    karaok_attr[2].music.volume.vocal_percent = 0;
    karaok_attr[2].music.volume.guitar_percent = 0;
    karaok_attr[2].music.volume.drums_percent = 0;
    karaok_attr[2].music.volume.other_percent = 100;

    music_size = frames * 2 * 2; // 2chn 16bit
    music_buf  = (char *)malloc(music_size);

    while (run_cnt-- > 0) {
        // read music's datas
        music_byte = fread(music_buf, 1, music_size, music_file);
        if (music_byte != music_size) {
            ret = fseek(music_file, 0, SEEK_SET);
            continue;
        }

        if (run_cnt % 600 == 0) {
            printf("%s:: now set vocal sound\n", __FUNCTION__);
            ret = rk_karaok_stream_set_attr(RK_KARAOK_STREAM_MUSIC, &karaok_attr[0]);
            if (ret != 0) {
                printf("rk_karaok_set_attr failed, ret %d\n", ret);
                goto EXIT;
            }
        } else if (run_cnt % 600 == 200) {
            printf("%s:: now set bypass sound\n", __FUNCTION__);
            ret = rk_karaok_stream_set_attr(RK_KARAOK_STREAM_MUSIC, &karaok_attr[1]);
            if (ret != 0) {
                printf("rk_karaok_set_attr failed, ret %d\n", ret);
                goto EXIT;
            }
        } else if (run_cnt % 600 == 400) {
            printf("%s:: now set music sound\n", __FUNCTION__);
            ret = rk_karaok_stream_set_attr(RK_KARAOK_STREAM_MUSIC, &karaok_attr[2]);
            if (ret != 0) {
                printf("rk_karaok_set_attr failed, ret %d\n", ret);
                goto EXIT;
            }
        }

        // write voice's data to process
        rk_karaok_send_music(music_buf, music_byte);
    }

    ret = rk_karaok_stream_stop(RK_KARAOK_STREAM_OUTPUT, 0);
    if (ret != 0) {
        printf("rk_karaok_stop failed, ret %d", ret);
        goto EXIT;
    }

    printf("%s:%d process done\n", __FUNCTION__, __LINE__);
EXIT:
    if (music_buf != NULL)
        free(music_buf);

    if (music_file != NULL)
        fclose(music_file);

    return 0;
}

