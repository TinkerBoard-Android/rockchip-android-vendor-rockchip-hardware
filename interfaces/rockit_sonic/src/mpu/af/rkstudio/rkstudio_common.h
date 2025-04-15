// SPDX-License-Identifier: GPL-2.0
/*
 * rkstudio common header file
 *
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd
 */
#ifndef _RKSTUDIO_COMMON_H
#define _RKSTUDIO_COMMON_H
#ifdef __cplusplus
extern "C" {
#endif
#include <stdint.h>

// components\rkstudio\dsp\rkstudio\basic\rkstudio_common.h
#define NUM_POINT_FADE 768
typedef enum _ST_RET {
    ST_OK                      = 0,
    ST_ERR_BAD                 = -1,
    ST_ERR_UNKNOWN             = -2,
    ST_ERR_NULL_PTR            = -3,
    ST_ERR_MALLOC              = -4,
    ST_ERR_OPEN_FILE           = -5,
    ST_ERR_VALUE               = -6,
    ST_ERR_READ_BIT            = -7,
    ST_ERR_TIMEOUT             = -8,
    ST_ERR_UNIMPLIMENTED       = -9,
    ST_ERR_UNSUPPORT           = -10,
    ST_ERR_SUSPEND             = -11,
    ST_ERR_NO_BUFFER           = -12,
    ST_ERR_HW_UNSUPPORT        = -13,
    ST_ERR_RETRY               = -14,
    ST_ERR_BASE                = -64,
    /* The error in stream processing */
    ST_ERR_INIT                = ST_ERR_BASE - 1,
    ST_ERR_FATAL_THREAD        = ST_ERR_BASE - 2,
    ST_ERR_NOMEM               = ST_ERR_BASE - 3,
    ST_ERR_OUTOF_RANGE         = ST_ERR_BASE - 4,
    ST_ERR_END_OF_STREAM       = ST_ERR_BASE - 5,
    /* The error in list */
    ST_ERR_LIST_BASE           = -128,
    ST_ERR_LIST_EMPTY          = ST_ERR_LIST_BASE - 1,
    ST_ERR_LIST_FULL           = ST_ERR_LIST_BASE - 2,
    ST_ERR_LIST_OUTOF_RANGE    = ST_ERR_LIST_BASE - 3,
} ST_RET;

enum FadeState {
    kFadeStateNone = 0,
    kFadeStateFadeOut = 1,
    kFadeStateFadeIn = 2,
    kFadeStateFadeOutEnd = 3,
    kFadeStateFadeInEnd = 4,
};

typedef struct _FadeWinSt {
    float       *pWindow;      /* reserved */
    int          nWinLen;      /* reserved */
} FadeWinSt;

typedef struct _SmoothParamSt {
    float   coeff;
    int     cnt;
} SmoothParamSt;

typedef struct {
    int set_coeff_flag;
    int fade_state_flag;
    int win_remain;  // remain len, max be window_len
    FadeWinSt *fadeWin;
} FadeWinCoeff;

typedef struct _BlockPro
{
    int            nSamplingRate;  /* sample rate of the audio block */
    int            bitRate;        /* bit rate of the audio block */
    int            nBlockSize;     /* block size of the audio block */
    float         *tmpBuffer;      /* 2 * nBlockSize * sizeof(float) bytes temporary buffer */
    FadeWinCoeff  *fadeWinCoeff;   /* fade in and out window */
    SmoothParamSt  smoothParam;    /* smooth coefficient */
    unsigned int   toolVersion;
    int            nReserve0;      /* reserved */
    int            nReserve1;      /* reserved */
} BlockPro;

typedef struct _Block
{
    BlockPro *pBlockProperties;
    float    *pSamples;         /* pointer to the sample buffer */
} Block;

#define RKST_ALIGN    8
#define RKST_ALIGN_UP(x) (((x) + (RKST_ALIGN -1)) & ~(RKST_ALIGN -1))
#define RKST_ALIGN_UP_SIZE(x, align) (((x) + ((align) -1)) & ~((align) -1))

#pragma pack(push, RKST_ALIGN)
typedef struct _BlockAlgo
{
    int         nInputs;          /* number of input pins */
    int         nOutputs;         /* number of output pins */
    BlockPro   *pBlockPro;        /* pointer to the array of pBlockPro common structure */
    int         methodType;

    float      *pParam;           /* pointer to the parameter memory */
    int         nParamSize;       /* size of the parameter memory, unit is Byte */
    void       *pAlgoCore;        /* pointer to the algorithm memory */
} BlockAlgo;
#pragma pack(pop)

// components\rkstudio\dsp\rkstudio\librkstudio.h
#define MAX_CMD 16

#pragma pack(push, 1)
typedef struct AlgoInfoSt_
{
    BlockAlgo algoSt;
    float **data_in;
    float **data_out;
    int custom_id;
    uint32_t flag0;

    void *param;
} AlgoInfoSt;
#pragma pack(pop)

typedef enum
{
    CALLBACK_INIT,
    CALLBACK_PROC,
    CALLBACK_DEINIT,
} STUDIO_CB_TYPE;

// components\rkstudio\dsp\rkstudio\librkstudio_common.h
#define FLAG_BYPASS_FLAG  (1 << 0)
#define FLAG_DEBUG_OUTPUT (1 << 16)
#define FLAG_EN_CALLBACK  (1 << 29)

#define FLAG_EN_IN        (1 << 30)
#define FLAG_EN_OUT       (1 << 31)

#define FLAG_BEFORE    (FLAG_EN_IN | FLAG_EN_OUT | FLAG_BYPASS_FLAG)
#define FLAG_AFTER    (FLAG_DEBUG_OUTPUT | FLAG_EN_CALLBACK)
typedef enum STUDIO_CMD_
{
    STUDIO_CMD_INIT_IMG = 0,
    STUDIO_CMD_SET_PARAM,
    STUDIO_CMD_GET_PARAM,
    STUDIO_CMD_LIB,
    STUDIO_CMD_WAVPART,
    STUDIO_CMD_SET_BYPASS,
    STUDIO_CMD_GET_INFO,
    STUDIO_CMD_GET_VERSION,
    STUDIO_CMD_RESET_IMG,
    STUDIO_CMD_DEINIT_IMG,
    STUDIO_CMD_SET_DEBUG_IO,
    STUDIO_CMD_FADE_OUT,
    STUDIO_CMD_FADE_IN,
} STUDIO_CMD;

typedef enum IMG_TYPE_
{
    IMG_ALGO = 0,
    IMG_HW   = 1,
    IMG_LIB  = 2,
    IMG_CHAN = 3,
    IMG_PARAM = 4,
    IMG_GROUP_PARAM = 4,
    IMG_GROUP_HW = 5,
} IMG_TYPE;

#pragma pack(push, 1)

typedef struct AlgoImgSt_
{
    unsigned int moduleSize;
    unsigned int paramSize;
    int customId;

    unsigned short  moduleId;
    unsigned short  moduleType;
    unsigned short  inChannels;
    unsigned short  outChannels;
    unsigned int    flag0;
    unsigned short  reserved[14];
    short *inputFrom;  // [2 * in_channels];  // 16bit module_id << 16 | 16bit channels
    short *outputTo;   // [2 * out_channels]; // 16bit module_id << 16 | 16bit channels
    float *param;
} AlgoImgSt;

typedef struct ImgHeadSt_
{
    uint32_t id;
    uint32_t type;
    uint32_t cnt;
    AlgoImgSt *moduleSt;
} ImgHeadSt;
#pragma pack(pop)

#define RKSTUDIO_FLAG_SET(st, flag, enable) \
    do { \
        if (enable) \
            (st)->flag0 |= (flag); \
        else \
            (st)->flag0 &= ~(flag); \
    } while (0)
#define RKSTUDIO_FLAG_GET(st, flag) \
    (((st)->flag0) & (flag))

// components\rkstudio\shared\rk2118\rkstudio\rkstudio_common.h
#define MAX_IMAGE 32

#pragma pack(1)
typedef struct ParamHeadSt_
{
    uint32_t head;
    uint32_t chip;     // 0x84600 : 2118
    uint16_t version0; // short/short   :1.01
    uint16_t version1; // short/short   :1.01
    uint32_t img_cnt;
    uint32_t img_size[MAX_IMAGE]; // image size
    uint32_t img_core[MAX_IMAGE]; // run core
    uint32_t canva_version;
    uint32_t canva_date;
    uint32_t img_id;
    uint32_t reserved[13];
    uint32_t *img_ptr[MAX_IMAGE]; // not store in param
} ParamHeadSt;
#pragma pack()

// components\rkstudio\dsp\rkstudio\interface\rkstudio_process.h
typedef enum _RK_STUDIO_TYPE {
    EN_LOUDNESS = 0x000,
    EN_LOUDNESS_LH,
    EN_LOUDNESS_LH_EXT,
    EN_LOUDNESS_LOW_END,
    EN_LOUDNESS_HIGH_END,

    EN_BASIC_DSP = 0x100,
    EN_BASIC_ARITH_ABS,
    EN_BASIC_ARITH_INV_SQRT,
    EN_BASIC_ARITH_EXP2,
    EN_BASIC_ARITH_LOG2,
    EN_BASIC_ARITH_LOG10,
    EN_BASIC_ARITH_SQRT,
    EN_BASIC_ARITH_DIV,
    EN_BASIC_ARITH_MUL,
    EN_BASIC_ARITH_INVERT,
    EN_BASIC_ARITH_ADD,
    EN_BASIC_ARITH_SUB,
    EN_BASIC_ARITH_RMS,
    EN_BASIC_ARITH_SUMMAT,
    EN_BASIC_ARITH_SQUARE_SUMMAT,

    EN_BASIC_LOGIC_ABSMAX = 0x10f,
    EN_BASIC_LOGIC_MAX,
    EN_BASIC_LOGIC_MIN,
    EN_BASIC_LOGIC_AB,
    EN_BASIC_LOGIC_ABCD,
    EN_BASIC_LOGIC_BUFFER_GATE,
    EN_BASIC_LOGIC_ZERO_COMP,
    EN_BASIC_LOGIC_ONESHOT_FALL,
    EN_BASIC_LOGIC_ONESHOT_FALLRST,
    EN_BASIC_LOGIC_ONESHOT_RISE,
    EN_BASIC_LOGIC_ONESHOT_RISERST,
    EN_BASIC_LOGIC_CALC,

    EN_BASIC_DSP_HOLD_VALUE = 0x11b,
    EN_BASIC_DSP_HOLD_ABSMAX,
    EN_BASIC_DSP_HOLD_MAX,
    EN_BASIC_DSP_HOLD_MIN,

    EN_BASIC_DSP_DELAY = 0x11f,
    EN_BASIC_DSP_VOL_DELAY,
    EN_BASIC_GAIN,
    EN_BASIC_GAIN_SLEW,
    EN_BASIC_POLY,
    EN_BASIC_DSP_DELAYLINE,
    EN_BASIC_GAIN_SLEW_DOUBLE,
    EN_BASIC_GAIN_SLEW_DOUBLE_EXT,
    EN_BASIC_ARITH_INVERT_MULTI,
    EN_BASIC_DSP_DELAY_MULTI,

    EN_BASIC_ARITH_EXP = 0x130,

    EN_DP = 0x200,
    EN_DP_ENV,
    EN_DP_ENV_EXT_DECAY,
    EN_DP_ENV_RMS,
    EN_DP_LIMITER,
    EN_DP_LIMITER_EXT,
    EN_DP_COMPRESSOR_RMS,
    EN_DP_COMPRESSOR_PEAK,
    EN_DP_COMPRESSOR_EXT_RMS,
    EN_DP_COMPRESSOR_EXT_PEAK,
    EN_DP_GATE,
    EN_DP_LIMITER_RATIO,
    EN_DP_LIMITER_PEAK,

    EN_FILTER = 0x300,
    EN_FILTER_1ST,
    EN_FILTER_2ND_GENERAL,
    EN_FILTER_2ND_PARAM_SHELF,
    EN_FILTER_2ND_COMMON,
    EN_FILTER_2ND_BESSEL_BUTTER,
    EN_FILTER_2ND_TONE,
    EN_FILTER_2ND_IIR,
    EN_FILTER_2ND_FIRSTORDERS,
    EN_FILTER_TEXTEQ,
    EN_FILTER_NONBARE,
    EN_FILTER_FIR,
    EN_FILTER_CROSSOVER_2WAY,
    EN_FILTER_CROSSOVER_3WAY,
    EN_FILTER_MISCE_DCBLOCKING,
    EN_FILTER_MISCE_STATEVARIABLE,
    EN_FILTER_MISCE_STATEVARIABLEQ,
    EN_FILTER_LOOKUP_TONE_PEAK,
    EN_FILTER_LOOKUP_COMMON,
    EN_FILTER_LOOKUP_BUTTER_BESSEL,
    EN_FILTER_GRAPHICAL_EQ,
    EN_FILTER_PREEMPHASIS,
    EN_FILTER_DEEMPHASIS,
    EN_FILTER_GRAPHICAL_EQ_COEFF,
    EN_FILTER_HIGH_ORDER,
    EN_FILTER_DYNAMIC_EQ,
    EN_FILTER_CROSSOVER_2WAY_DOUBLE,
    EN_FILTER_CROSSOVER_3WAY_DOUBLE,
    EN_FILTER_GRAPHICAL_EQ_GROUP_COEFF,
    EN_FILTER_HIGH_ORDER_DOUBLE,
    EN_FILTER_RESERVED0,
    EN_FILTER_CROSSOVER_4WAY,
    EN_FILTER_CROSSOVER_4WAY_DOUBLE,

    EN_FILTER_RESAMPLE_UP,
    EN_FILTER_RESAMPLE_DOWN,

    EN_FILTER_ALLPASS_DELAY,

    EN_DETECTORS = 0x400,
    EN_DETECTORS_SINGLE_BAND,
    EN_DETECTORS_SEVEN_BAND,
    EN_DETECTORS_MULTI_BAND,
    EN_DETECTORS_LOOKUP_INDEX,
    EN_DETECTORS_LOOKUP_RMS,
    EN_DETECTORS_LOOKUP_2D,

    EN_MIXERS = 0x500,
    EN_MIXERS_MERGE,
    EN_MIXERS_SINGLE,
    EN_MIXERS_MULTI,
    EN_MIXERS_STEREO,
    EN_MIXERS_CROSS,
    EN_SPLIT_SINGLE,
    EN_SPLIT_MULTI,
    EN_SPLIT_T_CONNECT,

    EN_MIXERS_SINGLE_SLEW,
    EN_MIXERS_MULTI_SLEW,
    EN_MIXERS_STEREO_SLEW,
    EN_MIXERS_CROSS_SLEW,
    EN_SPLIT_SINGLE_SLEW,
    EN_SPLIT_MULTI_SLEW,

    EN_FADER_BALANCE,
    EN_MATRIX_MIXER,

    EN_MUXES = 0x600,
    EN_MUXES_MUXES_SWITCH,
    EN_MUXES_MUXES_INDEX,
    EN_MUXES_DEMUXES_SWITCH,
    EN_MUXES_DEMUXES_INDEX,
    EN_MUXES_CROSSFADE,
    EN_MUXES_STATE_MACHINE,

    EN_NLP = 0x700,
    EN_NLP_CLIPPERS_HARD,
    EN_NLP_CLIPPERS_SOFT,
    EN_NLP_NONLINEAR,


    EN_SOURCE = 0X900,
    EN_SOURCE_CHIME,
    EN_SOURCE_DC,
    EN_SOURCE_OSC_BEEQ,
    EN_SOURCE_OSC_SAWTOOTH,
    EN_SOURCE_OSC_SINE,
    EN_SOURCE_OSC_SQUARE,
    EN_SOURCE_OSC_TRIANGLE,
    EN_SOURCE_VCO,
    EN_SOURCE_WHITENOISE,
    EN_SOURCE_SWEEP,
    EN_SOURCE_SWITCH,
    EN_SOURCE_PINKNOISE,

    EN_SOURCE_TRIGGER_SIGNAL = 0x980,
    EN_SOURCE_WAVPLAYER,
    EN_SOURCE_AVAS,

    EN_VC = 0Xa00,
    EN_VC_SIG_CONTROL,
    EN_VC_MULTI_CONTROL,
    EN_VC_SIG_CONTROL_SLEW,
    EN_VC_MULTI_CONTROL_SLEW,
    EN_VC_SIG_EXT_CONTROL_SLEW,
    EN_VC_GAINENVELOPE,
    EN_VC_MUTE,
    EN_VC_PLAY_FADE,
    EN_VC_MUTE_MULTI,
    EN_VC_SIG_CONTROL_SLEW_DB,
    EN_VC_SIG_CONTROL_SLEW_LINEAR,
    EN_VC_MULTI_CONTROL_SLEW_DB,
    EN_VC_MULTI_CONTROL_SLEW_LINEAR,

    EN_IN = 0xb00,
    EN_IN_AUDIO_INPUT,
    EN_IN_MULTI_INPUT,
    EN_IN_CORE_INPUT,
    EN_IN_DEBUG_INPUT,


    EN_OUT = 0xc00,
    EN_OUT_AUDIO_OUTPUT,
    EN_OUT_MULTI_OUTPUT,
    EN_OUT_CORE_OUTPUT,

    EN_HARDWARE = 0xd00,
    EN_HW_SAI0,
    EN_HW_SAI1,
    EN_HW_SAI2,
    EN_HW_SAI3,
    EN_HW_SAI4,
    EN_HW_SAI5,
    EN_HW_SAI6,
    EN_HW_SAI7,
    EN_HW_SAI8,
    EN_HW_SAI9,
    EN_HW_SAI10,
    EN_HW_SAI11,
    EN_HW_SAI12,
    EN_HW_SAI13,
    EN_HW_SAI14,
    EN_HW_SAI15,
    EN_HW_SAIMAX,

    EN_HW_PDM0 = 0xD22,
    EN_HW_PDM1,
    EN_HW_PDM2,
    EN_HW_PDM3,
    EN_HW_PDM4,
    EN_HW_PDM5,
    EN_HW_PDM6,
    EN_HW_PDM7,
    EN_HW_PDMMAX,

    EN_HW_SPDIFTX0 = 0xD2B,
    EN_HW_SPDIFTX1,
    EN_HW_SPDIFTX2,
    EN_HW_SPDIFTX3,
    EN_HW_SPDIFTX4,
    EN_HW_SPDIFTX5,
    EN_HW_SPDIFTX6,
    EN_HW_SPDIFTX7,
    EN_HW_SPDIFTXMAX,

    EN_HW_SPDIFRX0 = 0xD33,
    EN_HW_SPDIFRX1,
    EN_HW_SPDIFRX2,
    EN_HW_SPDIFRX3,
    EN_HW_SPDIFRX4,
    EN_HW_SPDIFRX5,
    EN_HW_SPDIFRX6,
    EN_HW_SPDIFRX7,
    EN_HW_SPDIFRXMAX,

    EN_HW_DECODE = 0xD40,
    EN_HW_IOMUX = 0xD50,
    EN_HW_GLOBAL_PARAM = 0xD60,

    EN_HW_COMPLEX_DEVICE = 0xD70,
    EN_HW_COMPLEX_DEVICE_INPUT = 0xD71,
    EN_HW_COMPLEX_DEVICE_OUTPUT = 0xD72,

    EN_RKALGO = 0xe00,
    EN_RKALGO_REVERB,
    EN_RKALGO_EARLYREF,
    EN_RKALGO_PHAT_SHIFT,
    EN_RKALGO_FREQUENCY_SHIFT,
    EN_RKALGO_SURROUND,
    EN_RKALGO_PHASE_VOCODER,
    EN_RKALGO_HOWLING_SUPPRESS,
    EN_RKALGO_PASS_THROUGH,
    EN_RKALGO_PHAT_STEREO,
    EN_RKALGO_ECNR,
    EN_RKALGO_WSOLA,
    EN_RKALGO_SEPARATION,
    EN_RKALGO_YIN,
    EN_RKALGO_FREQUENCY_SHIFT_IIR,
    EN_RKALGO_TDPSOLA,
    EN_RKALGO_DATTORRO_REVERB,

    EN_RKALGO_BUILTIN_DTS = 0xe88,
    EN_RKALGO_BUILTIN_DOLBY,

    EN_CUSTOM_ALGO = 0x1100,

    EN_EFFECT = 0x1200,
    EN_EFFECT_AUTOWAH,
    EN_EFFECT_FLANGER,
    EN_EFFECT_ECHO,
    EN_EFFECT_VIRTUALBASS,
    EN_EFFECT_PINGPONGECHO_MONO,
    EN_EFFECT_VIBRATO,

    EN_RKALGO_ALGO = 0xfe00,
    EN_RKALGO_HW = 0xff00,
} RK_STUDIO_TYPE;

typedef struct
{
    int algoType;
    int (*algoInit)(BlockAlgo *algoSt);
    int (*algoSetParam)(BlockAlgo* algoSt, void* pParam, uint32_t nParamOff, uint32_t nParamSize);
    int (*algoGetParam)(BlockAlgo* algoSt, void* pParam, uint32_t nParamOff, uint32_t* nParamSize);
    int (*algoGetAlgoSize)(BlockAlgo *algoSt);
    int (*algoProcess)(BlockAlgo *algoSt, float **dataIn, float **dataOut);
    int (*algoDestroy)(BlockAlgo *algoSt);
} RkStudioFunc;

#ifdef __cplusplus
}
#endif

#endif  // _RKSTUDIO_COMMON_H
