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

#ifndef RKAUDIO_VOCAL_H
#define RKAUDIO_VOCAL_H

/*--------------------------------------- include -----------------------------------*/
#include <stdio.h>
#include <stdlib.h>
#ifdef __cplusplus
extern "C" {
#endif

#define NUM_REF_CHANNEL 0

	typedef struct RKAudioMusicParam_
	{
		int		vocal_level_0;	// RL/RR human_voice
		int     guitar_level_0;	// RL/RR guitar_music
		int 	drums_level_0;	// RL/RR drums_music
		int     other_level_0;	// RL/RR other_music

		int		vocal_level_1;	// Mid human_voice
		int     guitar_level_1;	// Mid guitar_music
		int 	drums_level_1;	// Mid drums_music
		int     other_level_1;	// Mid other_music

		int		vocal_level_2;	// SL/SR human_voice 7.1
		int     guitar_level_2;	// SL/SR guitar_music 7.1
		int 	drums_level_2;	// SL/SR drums_music 7.1
		int     other_level_2;	// SL/SR other_music 7.1

		int 	sample_rate;
		int 	bit_persample;
	} RKAudioMusicParam;

	inline static void* rkaudio_music_param_init(int sample_rate, int bit_persample) {
		RKAudioMusicParam* param = (RKAudioMusicParam*)malloc(sizeof(RKAudioMusicParam));
		param->vocal_level_0 = 0;			/* 0 - 100% */
		param->guitar_level_0 = 0;			/* 0 - 100% */
		param->drums_level_0 = 0;			/* 0 - 100% */
		param->other_level_0 = 100;			/* 0 - 100% */

		param->vocal_level_1 = 100;			/* 0 - 100% */
		param->guitar_level_1 = 0;			/* 0 - 100% */
		param->drums_level_1 = 0;			/* 0 - 100% */
		param->other_level_1 = 0;			/* 0 - 100% */

		param->vocal_level_2 = 0;			/* 0 - 100% */
		param->guitar_level_2 = 0;			/* 0 - 100% */
		param->drums_level_2 = 0;			/* 0 - 100% */
		param->other_level_2 = 100;			/* 0 - 100% */
		param->sample_rate = sample_rate;
		param->bit_persample = bit_persample;

		return (void*)param;
	}
	/*----------------------------------------- �������� ---------------------------------------*/
	void rkaudio_vocal_separate_flush(void* st);
	void rkaudio_vocal_separate_destroy(void* st);
	int rkaudio_vocal_separate_process(void* st, short* pfSigIn, short* pfSigOut, short* pfSigOut1, short in_size);
	int rkaudio_vocal_bypass_process(void* st, short* pfSigIn, short* pfSigOut, short* pfSigOut1, short in_size);

	int rkaudio_vocal_separate_process_float(void* st, float** pfSigIn, float** pfSigOut, float** pfSigOut1, short in_size);
	int rkaudio_vocal_bypass_process_float(void* st, float** pfSigIn, float** pfSigOut, float** pfSigOut1, short in_size);

	void* rkaudio_vocal_separate_init(int mSampleRate, short nb_mic, short out_mic, short frame_size, void* param);

	int rkaudio_model_init(void* st, char* model_path);
	void rkaudio_model_destroy(void* st);

	int rkaudio_vocal_separate_param_get(void* st, void* param);

	int rkaudio_vocal_separate_param_set(void* st, void* param);


#ifdef __cplusplus
}
#endif

typedef void (*fn_rkaudio_vocal_separate_flush)(void* st);
typedef void (*fn_rkaudio_vocal_separate_destroy)(void* st);
typedef	int (*fn_rkaudio_vocal_separate_process)(void* st, short* pfSigIn, short* pfSigOut, short* pfSigOut1, short in_size);
typedef	int (*fn_rkaudio_vocal_bypass_process)(void* st, short* pfSigIn, short* pfSigOut, short* pfSigOut1, short in_size);
typedef	void* (*fn_rkaudio_vocal_separate_init)(int mSampleRate, short nb_mic, short out_mic, short frame_size, void* param);
typedef	int (*fn_rkaudio_vocal_separate_param_get)(void* st, void* param);
typedef	int (*fn_rkaudio_vocal_separate_param_set)(void* st, void* param);

typedef int (*fn_rkaudio_model_init)(void* st, char* model_path);
typedef void (*fn_rkaudio_model_destroy)(void* st);

#endif
