#ifndef _RKAUDIO_RHYTHM_INTERFACE_H_
#define _RKAUDIO_RHYTHM_INTERFACE_H_

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

	typedef enum Rtythm_
	{
		Drumtype = 1 << 0,
		LevelFreq = 1 << 1,
		LevelPower = 1 << 2,
		EnvFreq = 1 << 3,
		EnvTrack = 1 << 4,
	} Rtythm;

	typedef enum Drum_
	{
		DRUM_NOT_EXIST = 0,
		DRUM_EXIST = 1 << 0,
	} Drum;

	typedef enum RKrhythmEnable_
	{
		EN_DRUM = 1 << 0,
		EN_LEVEL_DETECT = 1 << 1,
		EN_ENV_DETECT = 1 << 2,
	} RKrhythmEnable;

	typedef struct RKrhythmParam_
	{
		/* Parameters of agc */
		char* uri;
		char* json;
		int model_en;
		void* drum_para;
		void* level_para;
		void* env_para;
	}RKrhythmParam;

	typedef struct RKDrumParam_
	{
		/* Parameters of Drum */
		float bw;
		short lpf_freq;
		short drum_freq_low;
		short drum_freq_high;
		short drum_freq_correct;
		short threhold;
		short detect_num;
		short pre_num;
		short after_num;
		float pre_ratio;
		float after_ratio;
		float amp_ratio;
	}RKDrumParam;

	typedef struct RKLDetectParam_
	{
		/* Parameters of Level Detect */
		short	band_num;
		float	start_band;	
		float	end_band;
		float	smooth_alpha;
	}RKLDetectParam;

	typedef struct RKEnvDetectParam_
	{
		/* Parameters of Env Detect */
		short	band_num;
		short	energy_domain;
		short	band_idx;
		float	start_band;
		float	end_band;
		float	env_alpha;
	}RKEnvDetectParam;

	inline static void* rkaudio_drum_param_init() {
		RKDrumParam* param = (RKDrumParam*)calloc(1, sizeof(RKDrumParam));
		param->bw = 1.5;		//filter Q
		param->lpf_freq = 120;	//low pass cutoff frequency
		param->drum_freq_low = 55;	
		param->drum_freq_high = 130;	
		param->drum_freq_correct = 200;
		param->threhold = 1000;	//low power threhold
		param->detect_num = 8;	//detect num >= 8;
		param->pre_num = 3;		
		param->after_num = 4;	//look ahead, it will delay the output,note that pre_num + after_num + 1 <= detect_num
		param->pre_ratio = 3;		//peak to pre frame
		param->after_ratio = 0.8f;	//peak to after frame//1.3
		param->amp_ratio = 0.9f;	//amplitude release
		return (void*)param;
	}
	
	inline static void* rkaudio_ldetect_param_init() {
		RKLDetectParam* param = (RKLDetectParam*)calloc(1, sizeof(RKLDetectParam));
		param->band_num = 10;		// band_num, like 8, It is best to be a multiple of 4.
		param->start_band = 31.25;		// start_freq like 20Hz
		param->end_band = 16000;		// end_freq like 8000Hz
		param->smooth_alpha = 0.8;  // decide the band energy change speed, like new = old * smooth_alpha + input * (1 - smooth_alpha);
		return (void*)param;
	}

	inline static void* rkaudio_env_detect_param_init() {
		RKEnvDetectParam* param = (RKEnvDetectParam*)calloc(1, sizeof(RKEnvDetectParam));
		//Envelop track
		param->band_num = 10;		// band_num, like 8,
		param->start_band = 31.25;		// start_freq like 20Hz
		param->end_band = 16000;		// end_freq like 8000Hz
		param->energy_domain = 1;	// if 1 track envelop in energy domain, 0 track envelop in peak domain
		param->band_idx = 6;		// if -1, means total env; 0 -> band_num in level detect, select one band;
		param->env_alpha = 0.99;    // decide the band energy change speed, like new = old * smooth_alpha + input * (1 - smooth_alpha);
		return (void*)param;
	}

	/* Set the Sub-Para which used to initialize the BF*/
	inline static void* rkaudio_rhythm_param_init()
	{
		RKrhythmParam* param = (RKrhythmParam*)malloc(sizeof(RKrhythmParam));
		param->uri = NULL;
		param->json = NULL;
		param->model_en = EN_LEVEL_DETECT;
		param->drum_para = rkaudio_drum_param_init();
		param->level_para = rkaudio_ldetect_param_init();
		param->env_para = rkaudio_env_detect_param_init();
		return (void*)param;
	}
	/* Set the Sub-Para which used to initialize the BF*/
	inline static void rkaudio_rhythm_param_destory(void* param_)
	{
		RKrhythmParam* param = (RKrhythmParam*)param_;
		if (param->drum_para != NULL) {
			free(param->drum_para); param->drum_para = NULL;
		}
		if (param->level_para != NULL) {
			free(param->level_para); param->level_para = NULL;
		}
		free(param); param = NULL;
	}

	void* rkaudio_rhythm_init(int rate, int bits, int src_chan, void* param);

	void rkaudio_rhythm_param_printf(void* param);

	int rkaudio_rhythm_short(void* st_ptr, short* in, short* out, int in_size);
	
	void rkaudio_rhythm_destory(void* st_ptr);

	void rkaudio_rhythm_param_destory(void* param_);

	short rkaudio_rhythm_state_invoke(void* st_ptr, Rtythm type);

	float* rkaudio_rhythm_address_invoke(void* st_ptr, Rtythm type);

#ifdef __cplusplus
}
#endif

#endif    
