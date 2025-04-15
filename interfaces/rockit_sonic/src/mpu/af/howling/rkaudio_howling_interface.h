#ifndef _RKAUDIO_HOWLING_INTERFACE_H_
#define _RKAUDIO_HOWLING_INTERFACE_H_

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REF_CHANNEL 2
#define REF_POSITION 1
#define REC_POSITION 0

	/**********************AES Parameter**********************/
	static float LimitRatio[2][3] = {
		/* low freq   median freq    high freq*/
		{   1.0f,        0.5f,          0.5f  },  //limit
		{   1.0f,        0.8f,          0.6f  },  //ratio
	};

	/**********************THD Parameter**********************/
	static float ThdSplitFreq[4][2] = {
		{ 0,0},//For low frequency
		{ 1500,2000},
		{ 2000,6000},
		{ 6000,8000},
	};

	static float ThdSupDegree[4][10] =
	{
		/* 2th		3th		4th		5th		6th		7th		8th		9th		10th	11th order  */
		{ 0.01f, 0.01f,	0.005f,	0.005f,		0,		0,		0,		0,		0,		0},
		{ 0.0005f, 0.0005f,   0.0005f,      0,		0,		0,		0,		0,		0,		0},
		{ 0.001f, 0.001f, 0.001f, 0.001f, 0.001f, 0.001f,	0,0,		0,		0,},
		{ 0.001f, 0.001f, 0.001f, 0.001f, 0.001f, 0.001f, 0,	0,		0,		0},
	};
	static float HardSplitFreq[5][2] = {
		{ 100,500},	//1 to 4 is select hard suppress freq bin
		{ 0,0},
		{ 0,0},
		{ 0,0},
		{ 500,3000},//freq use to calculate mean_G
	};
	static float HardThreshold[4] = { 0.35,0.15, 0.25, 0.15 };


	typedef enum RKHWEnable_
	{
		RKAUDIO_EN_NOTCH = 1 << 0,
		RKAUDIO_EN_SHIFT = 1 << 1,
		RKAUDIO_EN_VC = 1 << 2,
		RKAUDIO_EN_AF = 1 << 3,
		RKAUDIO_EN_PF = 1 << 4,
		RKAUDIO_EN_AES = 1 << 5,
		RKAUDIO_EN_HPF = 1<< 6,		//HPF to filter DC
		RKAUDIO_EN_Limiter = 1 << 7,
		RKAUDIO_EN_NLP = 1 << 8,
		RKAUDIO_EN_NN = 1<<9,
	} RKAUDIOEnable;

	typedef enum NotchFilterType_
	{
		EN_FreqWidth = 1 << 0,
		EN_QWidth = 1 << 1,
		EN_AdaptiveGain = 1 << 2,
	}NotchFilterType;

	/* Set the three Main Para which used to initialize the AEC,BF and RX*/
	typedef struct RKNOTCHParam_ {
		float Div_Num;
		float Fine_Tune;
		float Energy_Threshold;		//dB, only decide when to start notch detect
		float Freq_Div[10];
		float PAverage_Threshold[10];		//dB
		float PNeibor_Threshold[10];
		float PFund_Threshold[10];
		float fund_start;
		float fund_end;
		float Persist_Frame;			// post_gain will start apply when Persist_Frame is been detect;
		float Detect_Frame;			// Notch Filter will start apply when Detect_Frame is been detect as howling
		float Gain_Apply_Frame;			// post_gain will apply Gain_Apply_Frame, Gain_Apply_Frame must >= 1
		float Notch_Apply_Frame;			// notch filter will apply Notch_Apply_Frame, Notch_Apply_Frame must >= 1
		float SFreq_Num;				// maximum howling suppress freq;
		float notch_mode; 			// 0 means use frequency as notch width such 50, 100 Hz; 1 means use Q as notch width such 0.1, 1
		float FreqWidth;
		float notch_gain;
		float post_gain;
		float reserve[10];
	} RKNOTCHParam;

	typedef struct RKSHIFTParam_
	{
		float Shift_Mode; 			// 0:FIR_Filter, 1:IIR_Filter which fixed 6 filter tap
		float Fir_filter_Tap;		// must be odd, such 59,91;and response delay is 30,46
		float Shift_Freq;			// i.e Hz;
		float reserve[10];
	}RKSHIFTParam;

	typedef struct RKVCParam_
	{
		float FsRatio;	// freq shift ratio
		float FreqApply;	// 0:time domain and may cause vibrate; 1: frequency domain,can avoid vibrate, but will cause one Frame delay
		float reserve[10];
	}RKVCParam;

	typedef struct RKAFParam_
	{
		float filter_len;
		float delay_len;
		float af_ref_threshold;
		float af_mic_threshold;
		float start_freq;
		float end_freq;
		float adapt_rate;
		float jump_len;
		float auto_adapted;
		float dual_filter;
		float two_path;
		float reserve[10];
	}RKAFParam;

	typedef struct RKPFParam_
	{
		float fast_filter_len;	//note that when af is enable, fast_filter_len must less than filter_len;
		float delay_len;			//note that when af is enable, delay_len will be ingore;
		float start_freq;
		float end_freq;
		float alpha;
		float reserve[10];
	}RKPFParam;

	typedef struct RKAudioAESParameter_ {
		float	Beta_Up;
		float	Beta_Down;
		float	Beta_Up_Low;
		float	Beta_Down_Low;
		float	low_freq;
		float	high_freq;
		float   start_freq;
		float	end_freq;
		float	THD_Flag;
		float	HARD_Flag;
		float	LimitRatio[2][3];
		float	ThdSplitFreq[4][2];
		float	ThdSupDegree[4][10];
		float	HardSplitFreq[5][2];
		float	HardThreshold[4];
		float 	reserve[10];
	} RKAudioAESParameter;

	typedef struct RKHPFParam_
	{
		float fc;
		float bw;
	}RKHPFParam;

	typedef struct RKLimitParam_ {
		float* PLimit;
		float* graph_x;
		float* graph_y;
	}RKLimitParam;

	typedef struct RKNlpParam_
	{
		float alpha;
		float reserve[10];
	}RKNlpParam;

	typedef struct RKNNParam_
	{
		float energy_threhold;
		float mean_pow_threhold;
		float bank_num;
		float layer_num;
		float Persist_Frame;
		float SFreq_Num;				// maximum howling suppress freq;
		float notch_mode; 				// 0 means use frequency as notch width such 50, 100 Hz; 1 means use Q as notch width such 0.1, 1
		float FreqWidth;
		float notch_gain;
		float post_gain;
		float post_start_pow; 		// reserve[0]: only if mic power < reserve[0], post_gain will enable
		float post_freq_num; 			// reserve[1]: only if reserve[1] number frequency is detect as howling frequency and contiunal Persist_Frame, post_gain will enable
		float start_freq; //Hz
		float end_freq; 	//Hz
		float reserve[10];
		char * model_path;
	}RKNNParam;

	typedef struct RKHowlingParam_
	{
		char* uri;
		char* json;
		/* Parameters of agc */
		int model_en;
		float ref_pos;
		float drop_ref_chan;
		float pre_gain;
		void* notch_para;
		void* shift_para;
		void* vc_para;
		void* af_para;
		void* pf_para;
		void* aes_para;
		void* hpf_para;
		void* limit_para;
		void* nlp_para;
		void* nn_para;
	}RKHowlingParam;

	static float Freq_Div[4] = { 100, 1600, 8000, 14000 };
	static float PAverage_Threshold[4] = { 10, 10, 10, 10};	//{ 10, 16, 12};
	static float PNeibor_Threshold[3] = { -1, -1, -1 };		// { 17, 17, 8}
	static float PFund_Threshold[3] = {5, 5, 5};	//{2, 10, 60, 100, -3}
	/* Set the Sub-Para which used to initialize the DELAY*/
	inline static void* rkaudio_notch_param_init() {
		RKNOTCHParam* param = (RKNOTCHParam*)malloc(sizeof(RKNOTCHParam));
		param->Div_Num = 3;
		param->Fine_Tune = 1;			// 1: Use Fine Frequency Detect; 0: Corse Frequency Detect;
		param->Energy_Threshold = -50;		//dB, only decide when to start notch detect
		int i;
		for (i = 0; i < param->Div_Num; i++){
			param->Freq_Div[i] = Freq_Div[i];
			param->PAverage_Threshold[i] = PAverage_Threshold[i]; // dB, last one is total threshold
			param->PNeibor_Threshold[i] = PNeibor_Threshold[i];
			param->PFund_Threshold[i] = PFund_Threshold[i];
		}
		param->Freq_Div[i] = Freq_Div[i];

		param->fund_start = 80;			// Hz
		param->fund_end = 250;			// Hz
		param->Persist_Frame = 5;		// continual detect frame;
		param->Detect_Frame = 3;		// continual suppress frame;
		param->Gain_Apply_Frame = 32;
		param->Notch_Apply_Frame = 16;
		param->SFreq_Num = 20;			// maximum suppress freq, must be divisible by 4, like 4, 8, 12 ...;
		param->notch_mode = EN_FreqWidth | EN_AdaptiveGain; 			// 0 means use frequency as notch width such 50, 100 Hz; 1 means use Q as notch width such 0.1, 1
		param->FreqWidth = 50;			// Hz or Q
		param->notch_gain = -20;				// notch gain, if EN_AdaptiveGain its will be ingore
		param->post_gain = -10;			// total gain, when howling can't not be suppresion, will apply post_gain
		param->reserve[0] = -10; 		// reserve[0]: only if mic power < reserve[0], post_gain will enable
		param->reserve[1] = 5; 			// reserve[1]: only if reserve[1] number frequency is detect as howling frequency and contiunal Persist_Frame, post_gain will enable
		return (void*)param;
	}

	/* Set the Sub-Para which used to initialize the ANR*/
	inline static void* rkaudio_shift_param_init() {
		RKSHIFTParam* param = (RKSHIFTParam*)malloc(sizeof(RKSHIFTParam));
		param->Shift_Mode = 1;			// 0:FIR_Filter, 1:IIR_Filter which fixed 6 filter tap
		param->Fir_filter_Tap = 151;	// must be odd, such 59,91,;and response delay is 30,46;tipically 151(which is pre_store using LS method)
		param->Shift_Freq = -2.5;		// i.e Hz;
		return (void*)param;
	}

	/* Set the Sub-Para which used to initialize the Dereverb*/
	inline static void* rkaudio_vc_param_init() {
		RKVCParam* param = (RKVCParam*)malloc(sizeof(RKVCParam));
		param->FsRatio = 0.75;	// freq shift ratio
		param->FreqApply = 1;	// 0:time domain and may cause vibrate; 1: frequency domain,can avoid vibrate, but will cause one Frame delay
		return (void*)param;
	}

	inline static void* rkaudio_af_param_init() {
		RKAFParam* param = (RKAFParam*)malloc(sizeof(RKAFParam));
		param->filter_len = 3;	// freq shift ratio
		param->delay_len = 3;//delay ref fram;
		//param->delay_len = 1;//delay ref fram;
		param->af_ref_threshold = 10;	//int16
		param->af_mic_threshold = 10;
		param->start_freq = 200;		//not use now
		param->end_freq = 48000;
		param->adapt_rate = 0.15;
		param->jump_len = 0;
		param->auto_adapted = true;
		param->dual_filter = false;
		return (void*)param;
	}

	inline static void* rkaudio_pf_param_init() {
		RKPFParam* param = (RKPFParam*)malloc(sizeof(RKPFParam));
		param->fast_filter_len = 4;	// freq shift ratio
		param->delay_len = 1;//delay ref fram;
		param->start_freq = 0;
		param->end_freq = 300;
		param->alpha = 0.995f;
		return (void*)param;
	}
	inline static void* rkaudio_aes_param_init() {
		RKAudioAESParameter* param = (RKAudioAESParameter*)malloc(sizeof(RKAudioAESParameter));
		//param->Beta_Up = 0.005f; /* �����ٶ� -3588.0f to compatible old json*/
		param->Beta_Up = 0.001f;
		param->Beta_Down = 0.002f; /* �½��ٶ� */
		param->Beta_Up_Low = 0.001f; /* ��Ƶ�����ٶ� */
		param->Beta_Down_Low = 0.002f; /* ��Ƶ�½��ٶ� */
		param->low_freq = 1000;
		param->high_freq = 3750;
		param->start_freq = 0;		//its must inside af arrange
		param->end_freq = 400;
		param->THD_Flag = 0;	/* 1 open THD, 0 close THD */
		param->HARD_Flag = 0;	/* 1 open Hard Suppress, 0 close Hard Suppress */
		int i, j;
		for (i = 0; i < 2; i++)
			for (j = 0; j < 3; j++)
				param->LimitRatio[i][j] = LimitRatio[i][j];
		for (i = 0; i < 4; i++)
			for (j = 0; j < 2; j++)
				param->ThdSplitFreq[i][j] = ThdSplitFreq[i][j];//not use yet
		for (i = 0; i < 4; i++)
			for (j = 0; j < 10; j++)
				param->ThdSupDegree[i][j] = ThdSupDegree[i][j];//not use yet

		for (i = 0; i < 5; i++)
			for (j = 0; j < 2; j++)
				param->HardSplitFreq[i][j] = HardSplitFreq[i][j];//not use yet
		for (i = 0; i < 4; i++)
			param->HardThreshold[i] = HardThreshold[i];
		return (void*)param;
	}
	inline static void* rkaudio_hpf_param_init() {
		RKHPFParam* param = (RKHPFParam*)malloc(sizeof(RKHPFParam));
		param->fc = 60;	// freq shift ratio
		param->bw = 1;
		return (void*)param;
	}
	static float PLimit[6] = { 200, 0, 200, 0, 0, 5, };
	static float GraphX[5] = { -35, -25, -10, -2, 6 };
	static float GraphY[5] = { -40, -25, -10, -3, 0 };
	inline static void* rkaudio_limit_param_init() {
		RKLimitParam* param = (RKLimitParam*)malloc(sizeof(RKLimitParam));
		param->PLimit = PLimit;
		param->graph_x = GraphX;
		param->graph_y = GraphY;
		return (void*)param;
	}
	inline static void* rkaudio_nlp_param_init() {
		RKNlpParam* param = (RKNlpParam*)malloc(sizeof(RKNlpParam));
		param->alpha = 0.3f;	// freq shift ratio
		return (void*)param;
	}

	inline static void* rkaudio_nn_param_init(){
		RKNNParam* param = (RKNNParam *)malloc(sizeof(RKNNParam));
		param->energy_threhold = 80;
		param->mean_pow_threhold = 2;
		param->bank_num = 64;//96
		param->layer_num = 5;
		param->model_path = (char *)"./dpcrn_AlignC_76M_1frm_new_rsa.bin";//dpcrn_79M_1frm_rsa.bin
		param->Persist_Frame = 5;		// continual detect frame;
		param->SFreq_Num = 20;			// maximum suppress freq, must be divisible by 4, like 4, 8, 12 ...;
		param->notch_mode = EN_FreqWidth; 			// 0 means use frequency as notch width such 50, 100 Hz; 1 means use Q as notch width such 0.1, 1
		param->FreqWidth = 50;			// Hz or Q
		param->notch_gain = -20;				// notch gain, if EN_AdaptiveGain its will be ingore
		param->post_gain = 0;			// total gain, when howling can't not be suppresion, will apply post_gain
		param->post_start_pow = -10; 		// reserve[0]: only if mic power < reserve[0], post_gain will enable
		param->post_freq_num = 5; 			// reserve[1]: only if reserve[1] number frequency is detect as howling frequency and contiunal Persist_Frame, post_gain will enable
		param->start_freq = 200; //Hz
		param->end_freq = 16000; 	//Hz
		return (void*)param;
	}

	/* Set the Sub-Para which used to initialize the BF*/
	inline static void* rkaudio_howling_param_init()
	{
		RKHowlingParam* param = (RKHowlingParam*)malloc(sizeof(RKHowlingParam));
		param->uri = NULL;
		param->json = NULL;
		//param->model_en = RKAUDIO_EN_SHIFT | RKAUDIO_EN_NOTCH;// RKAUDIO_EN_NOTCH;
		//param->model_en = RKAUDIO_EN_NOTCH | RKAUDIO_EN_NOTCH | RKAUDIO_EN_Limiter;
		//param->model_en = RKAUDIO_EN_Limiter | RKAUDIO_EN_SHIFT | RKAUDIO_EN_NOTCH;
		param->model_en = RKAUDIO_EN_NN | RKAUDIO_EN_Limiter;
		//param->model_en = RKAUDIO_EN_SHIFT;//RKAUDIO_EN_AF;RKAUDIO_EN_PF
		//param->model_en = RKAUDIO_EN_SHIFT | RKAUDIO_EN_NOTCH | RKAUDIO_EN_Limiter | RKAUDIO_EN_HPF;
		//param->model_en = RKAUDIO_EN_Limiter;
		param->ref_pos = REF_POSITION;		//1: mic mic ref ref, 0: ref ref mic mic
		param->drop_ref_chan = 0;
		param->pre_gain = 0;	//dB
		param->notch_para = rkaudio_notch_param_init();
		param->shift_para = rkaudio_shift_param_init();
		param->vc_para = rkaudio_vc_param_init();
		param->af_para = rkaudio_af_param_init();
		param->pf_para = rkaudio_pf_param_init();
		param->aes_para = rkaudio_aes_param_init();
		param->hpf_para = rkaudio_hpf_param_init();
		param->limit_para = rkaudio_limit_param_init();
		param->nlp_para = rkaudio_nlp_param_init();
		param->nn_para = rkaudio_nn_param_init();
		return (void*)param;
	}

	inline static void rkaudio_howling_param_destory(void* param_)
	{
		RKHowlingParam* param = (RKHowlingParam*)param_;
		free(param->notch_para); param->notch_para = NULL;
		free(param->shift_para); param->shift_para = NULL;
		free(param->vc_para); param->vc_para = NULL;
		free(param->af_para); param->af_para = NULL;
		free(param->pf_para); param->pf_para = NULL;
		free(param->aes_para); param->aes_para = NULL;
		free(param->hpf_para); param->hpf_para = NULL;
		free(param->limit_para); param->limit_para = NULL;
		free(param->nlp_para); param->nlp_para = NULL;
		free(param->nn_para); param->nn_para = NULL;
		free(param); param = NULL;
	}

	void* rkaudio_howling_init(int rate, int bits, int src_chan, int ref_chan, void* param);

	void rkaudio_howling_param_printf(void* param);

	int rkaudio_howling_param_set(void* st_ptr, int rkaudio_enable, int rkaec_enable, int rkbf_enable);

	void rkaudio_howling_gain_set(void* st_ptr, short gain);

	int rkaudio_howling_short(void* st_ptr, short* in, short* out, int in_size);

	int rkaudio_howling_float(void* st_ptr, float** in, float** out, int in_size);

	void rkaudio_howling_destory(void* st_ptr);

	void rkaudio_howling_param_destory(void* param_);

   void rkaudio_howling_param_license_path_set(void* st_ptr, char* license_path);

#ifdef __cplusplus
}
#endif

typedef void* (*fn_rkaudio_howling_init)(int rate, int bits, int src_chan, int ref_chan, void *param);
typedef void  (*fn_rkaudio_howling_destory)(void* handle);
typedef int   (*fn_rkaudio_howling_short)(void *handle, short *in, short *out, int in_size);
typedef void  (*fn_rkaudio_howling_param_printf)(void *param);

#endif    // _RKAUDIO_PREPROCESS_H_
