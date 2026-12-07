/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// AIC23 Codec C header file.
///
/// <B>REVISION</B>
/// @li	01/30/2002 T. johnson
///		Initial Creation.
/// @li 11/03/2003 M.GAO	<br>
///     Cleaned up to fit 2.0 design.
/// @li 02/27/2004 M.GAO	<br>
///		Redefine PF_MODULATOR to make sure function pointer conform with the
///		function it points to.
/// @li 03/09/2004 M.GAO	<br>
///		Added XMIT_preemphasisFIR function prototype definition.
///
#ifndef XMIT_INC__H
#define XMIT_INC__H
/*----------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "string.h"
#include "math.h"

/*-- CONFIGURATION CONSTANTS -------------------------------------------------*/
/* This even number determines how many output samples are processed by a
 * single call of the SRC converter.  It is only used in DECODED_ENCODING
 * There are two buffers used to buffer the data of the SRC with the fixed
 * buffer sizes used by the CODEC ISR's (typically 64).  The size of these
 * buffers will be XMIT_SAMPLES*2.5*2, where 2.5 is the SRC ratio and we
 * need approximately 2X the number of samples.  Minimum value for XMIT_SAMPLES
 * should be 14.  There is no maximum other than the buffer required will
 * grow too large.  The SRC will be more efficient if called less frequently
 * (i.e. works on a larger number of samples */
#define XMIT_SAMPLES	14
#define XMIT_OUTPUT		35		//' basically XMIT_SAMPLES*2.5


#define XMIT_Modulator(a)	StereoMod.pfModulator(a)

// Band constants for MyFi HW, version 1
#define MAX_CHANNEL1	1049
#define MIN_CHANNEL1	911
#define MAX_DIVIDER1	1049

// Band constants for MyFi HW, version 1
#define MAX_CHANNEL2	1079			// this will need to be adjusted once we find out where the
#define MIN_CHANNEL2	875				// upped edge of the band is.

 
#define MAX_CHANNEL		StereoMod.MaxFreq
#define MIN_CHANNEL		StereoMod.MinFreq
#define CHANNELCOUNT 	StereoMod.ChanCount 
#define CHANNELCOUNT_1	((MAX_CHANNEL1 - MIN_CHANNEL1)/2)+1
#define CHANNELCOUNT_2	((MAX_CHANNEL2 - MIN_CHANNEL2)/2)+1

#define MAXAUDIOGAIN	12		// maximum audio gain is 12dB
#define MINAUDIOGAIN	-6		// minimum audio gain
#define GAINSTEP		29204	// -1dB per step, 0.891


#define MYFI_TIMEOUT	36000	// 3 minutes timer

/*-- SHARED DEFINITIONS ------------------------------------------------------*/
enum {
		LOOPTHRU_ENCODING = 0,
		DECODED_ENCODING = 1,
		NO_ENCODING = 3,
		NO_OUTPUT,
		INTERNAL_ANT,
		EXTERNAL_ANT};


enum {
		XMIT_INC = 0,
		XMIT_DEC,
		XMIT_SET};

typedef enum phase
{
	SIN = 0,
	COS
} PHASE;
/*-- TYPEDEFS ----------------------------------------------------------------*/
//' This structure is used to buffer the input data with the sample rate converter.
typedef struct xmitbuffer
{
		int *pSumInput;
		int *pSumOutput;
		int *pDiffInput;
		int *pDiffOutput;
		int *pSumBegin;
		int *pDiffBegin;
		int Samples;			// number of valid samples in buffer
		int Length;				// size of buffer
		int Reserved;			// number of buffers to carry over from previous buffer compression
		int Minimum;			// minimum number of samples that must be present in buffer.
} XMITBUFFER;

 #if 0                                                                                
//' If you change this structure, make sure you changes oscillator.asm                                                                                
typedef struct oscillator
{
		//long fs;
		//int freq;
		//int	output;
		int tap1;
		int	tap2;
		int coef1;
		int hilberttap1;
		int hilberttap2;
//'		int coef2;
		//float Gain;
} OSCILLATOR;
 #endif

//' This structure is used to provide a buffer between the 64 samples of input
//' data

//' If you change this structure, make sure you changes carriergen.asm
typedef struct two_pase
{
	long Avg;
//	OSCILLATOR *InPhase;
	int Sample;
	int Offset;
	// These members are for the carrier generator
	int Coef;			// oscillator coefficient
	int Tap1;			// tap for oscillator
	int Tap2;			// tap for oscillator
	int HTap;			// tap for hilbert transform
	int HTap2;			// tap for hilbert transform
} TWO_PHASE;


#ifndef __FIR_FILTER
#define __FIR_FILTER
//' Do insert anything into this structure.  Data can be appeded to the end
//' of the structure without consequence.
typedef struct fir_filter
{
	int Length;
	int *Delay;
	int *Coeff;
	int *pOutput;
	int *pInput;
} FIR_FILTER;
#endif

//' Do not modify this structure without modifying xmit_zerodc.asm
typedef struct zero_dc
{
	long Avg;
	int Offset;		// delay for numerator
} ZERO_DC;



//' Do insert anything into this structure.  Data can be appeded to the end
//' of the structure without consequence.
typedef struct biquad
{         
	int	d1;	//'			Intermediate value
	int z1;	//'			Tap1
	int z2;	//'			Tap2
	
	int b1;
	int b2;
	int b0;
	
	int a1;
	int a2;
	int g;
} BIQUAD;

//' Do not modify this strucure unless SRC.asm is modified.
typedef struct srcdata
{
	int *Input;			//' input data pointer
	int *Output;		//' output data pointer
	int *pFIRBegin;		//' points to beginning of FIR
	int *pCoeff;		//' points to the first coefficient to be used
	int Samples;		//' total number of output samples to process.
} SRCDATA;

typedef struct energy
{
	int *pInput;
	int EnergyHigh;
	int EnergyLow;
	int PeakHigh;
	int PeakLow;
} ENERGY;

struct modulator;	
typedef int (* PF_MODULATOR)( struct modulator *);

typedef struct modulator
{
	long Energy;		//' estimated sum energy
	long Peak;			//' Peak of output, decays exponentially over time
	int *pCarrier;		//' points to the carrier
	int *pInPhase;		//' points to the in-phase pilot tone
	int *pSum;			//' points to the sum audio channel
	int *pDiff;			//' points to the diff audio channel
	int	Type;			//' is source of audio 44.1kHz or 110kHz
	int Gain;			//' applied output gain (only cut).  Keeps output from
						//' saturating
	int Stereo;			//' when non-zero and positive, stereo transmission
	int Count;			//' keeps track of when gain adjustments should be done.
	int MaxGain;		//' maximum gain allowed.  Dynamically set.
	int *OutputLeft;	//' Left channel output pointer
	int *OutputRight;	//' Right channel output pointer
	int Mute;			//' when non-zero, mute the output to the audio
//	int TapSum;			//' sum tap
//	int TapDiff;		//' diff tap
//	int SumGain;		//' sum gain
//	int DiffGain;		//' diff gain
	int DiffTaps[26];
	int SumTaps[26];
//	int HPFSumTaps[3];
//	int HPFDiffTaps[3];
	int ChannelMax;
	int AudioGain;		//' set by Woid.MyFiGain, this adjusts the input audio to xmit_modulator.asm
	int MinFreq;		//' min-frequency the transmitter can tune to.
	int MaxFreq;		//' max-frequency the transmitter can tune to.
	PF_MODULATOR pfModulator;	//' pointer to which modulator is being used.
	int ChanCount;		//' number of channels supported.
} MODULATOR;


typedef struct frequency
{
	int Channel;
	int Divider;
} FREQUENCY;


extern FIR_FILTER FIRPremphasisLeft;
extern FIR_FILTER FIRPremphasisRight;
extern FIR_FILTER FIRDeemphasisLeft;
extern FIR_FILTER FIRDeemphasisRight;
extern int FIRDeemphasisLeftTaps[17+1];	
extern int FIRDeemphasisRightTaps[17+1];

extern MODULATOR StereoMod;
extern XMITBUFFER EncoderBuffer;
extern SRCDATA DifSRCData;
extern SRCDATA SumSRCData;
extern XMITBUFFER SRCBuffer;
extern ENERGY EnergyInputLeft;
extern ENERGY EnergyInputRight;
extern TWO_PHASE Carrier;


/*-- FUNCTION PROTOTYPES -----------------------------------------------------*/
int XmitSetup(int);
//int Oscillator(OSCILLATOR *);
extern int CarrierGen(TWO_PHASE *);
//int Biquad(int);
//int BiquadFull(int);
void SetAR0(void *);
void SRC(SRCDATA *);
int XMIT_SetFreq(int, int);
int XMIT_Ctrl(int);
int XMIT_Modulator_1(MODULATOR *);		// this version is for version 1.0 of HW
int XMIT_Modulator_2(MODULATOR *);		// this version is for extended range MyFi, version 2.0
void XMIT_SumDiff(MODULATOR *);
int XMIT_CompressBuffer( XMITBUFFER *);
int XMIT_FIR(FIR_FILTER *);
void XMIT_Energy(ENERGY *);
//int XMIT_ZeroDC(ZERO_DC *, int Input);
void XMIT_SortChannel(int *Input, int *Left, int *Right, int Length);
void XMIT_SetAudioGain(void);

extern void XMIT_SRC_Init_Coeff(int *, int);
extern void XMIT_SRC(SRCDATA *);

extern int XMIT_preemphasisFIR(FIR_FILTER *);

/*----------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*----------------------------------------------------------------------------*/
#endif /* XIM_INC__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

