/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provide Codec PCM handles for various recording modes.
///
/// <B>REVISION</B>
/// @li 12/13/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../audio/audio.h"
#include "../encoder/encoder.h"
#include "../fmxmit/xmit_inc.h"
#include "codec.h"
#include "codec_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
extern int 	CODEC_micLPF(FIR_FILTER *);

#ifdef MIC_CLEAN
/* bobris (MIC=clean): mic clean-up in place of CODEC_micLPF, one 64-sample
   block (BUF_OUTPUTSIZE/4) at a time, delayed by 150 ms: see MIC_ctl.c.
   ENCODER_releaseObj calls MIC_close. */
extern void MIC_reset(void);
extern int * MIC_block(int * buf, int paused);
#endif

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
#pragma DATA_SECTION( FIRMicRecord, ".encoder_global")
// This is a low pass filter to eliminate the background noise.
FIR_FILTER FIRMicRecord;

#pragma DATA_SECTION( FIRMicTaps, 	".encoder_global")
// Plus one for input sample, SEE TUNER_DeemphasisFir.asm.
//int FIRMicTaps[22+1];
int FIRMicTaps[24+1];	// added two more for Biquad for DC-blocking filter

#pragma DATA_SECTION( LeftInputEnergy, 	".encoder_global")
#pragma DATA_SECTION( RightInputEnergy,	".encoder_global")
st_AUDIOENERGY LeftInputEnergy;
st_AUDIOENERGY RightInputEnergy;

// Line-in shares these two globals with Radio.
extern int * leftChannel;
extern int * rightChannel;
/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(CODEC_micPcmGet, ".encoder_code")
///
/// Function serves as the mic record PCM data get handle.
///
/// @param pcmBuf
///			PCM data buffer.
/// @param len
///			Available PCM data length in words.
///
void CODEC_micPcmGet(int * pcmBuf, int len)
{
	unsigned short i;
	int *          pDstLeft;
	int *          pDstRight;
	
	if(FALSE == ENCODER_getInputBuf(&pDstLeft, &pDstRight))
	{
		// Encoder can not keep up, out of sync.
		asm(" nop");
	}
	else
	{	
#ifdef MIC_CLEAN
		len = len/2;
		// a block from 150 ms ago, or none yet (MIC_ctl.c)
		pcmBuf = MIC_block(pcmBuf, Encoder.encode.nested);
		if(0 == pcmBuf) return;
		for (i = 0; i < len; i++)
		{
			*pDstLeft = *pDstRight++ = *pcmBuf++;
			LeftInputEnergy.pFrame =
			RightInputEnergy.pFrame = pDstLeft++;
			AUDIO_energy(&LeftInputEnergy);
			AUDIO_energy(&RightInputEnergy);
		}
#else
		len = len/2;	
		for (i = 0; i < len; i++)
	    {    
			// put the input data into the beginning of the taps array.
			//FIRMicTaps[0] = *pSrcLeft++;
			FIRMicTaps[2] = *pcmBuf++;
	      			
			// apply LPF filter
			*pDstLeft = *pDstRight++ = CODEC_micLPF(&FIRMicRecord);
			LeftInputEnergy.pFrame =
			RightInputEnergy.pFrame = pDstLeft++;
			AUDIO_energy(&LeftInputEnergy);
			AUDIO_energy(&RightInputEnergy);
	    }
#endif
		ENCODER_putInputBuf();
	}
}


#pragma CODE_SECTION(CODEC_linePcmGet, ".encoder_code")
///
/// Function serves as the line-in record PCM data get handle.
///
/// @param pcmBuf
///			PCM data buffer.
/// @param len
///			Available PCM data length in words.
///
void CODEC_linePcmGet(int * pcmBuf, int len)
{
	int * pEncDstLeft;
	int * pEncDstRight;
	int   dataLen = len/2;
	
	leftChannel  = pcmBuf;
	rightChannel = pcmBuf + dataLen;
	
	if(FALSE == ENCODER_getInputBuf(&pEncDstLeft, &pEncDstRight))
	{
		// Encoder can not keep up, out of sync.
		asm(" nop");
	}
	else 
	{
		memcpy(pEncDstLeft, leftChannel, dataLen);
		memcpy(pEncDstRight, rightChannel, dataLen);
		ENCODER_putInputBuf();
	}
}

#pragma CODE_SECTION(CODEC_linePcmPut, ".encoder_code")
///
/// Function serves as the line-in PCM data put handle.
///
/// @param pcmBuf
///			PCM data buffer.
/// @param len
///			Pending PCM data length in words.
///
void CODEC_linePcmPut(int * pcmBuf, int len)
{
	unsigned int i;
	int			 dataLen = len/2;
	int *        pTmp;
	int *        left;
	int *        right;
	
	pTmp  = pcmBuf + dataLen;
	left  = leftChannel;
	right = rightChannel;
	
	for (i = 0; i < dataLen; i++)
	{
		*pcmBuf++ = *left;
		*pTmp++   = *right;
			
		LeftInputEnergy.pFrame  = left++;
		RightInputEnergy.pFrame = right++;
		AUDIO_energy(&LeftInputEnergy);
		AUDIO_energy(&RightInputEnergy);
	}						
}


#pragma CODE_SECTION(CODEC_recordHdlReset, ".encoder_code")
///
/// Function resets the encoder codec handle controls.
///
void CODEC_recordHdlReset(void)
{
	unsigned short i;
	
	ENCODER_resetInputBuf();
	
	if(AM_RECMIC == Audio.mode)
	{
		// Initialize FIR flter.
		// not used for FIR_PreemphasisFIR
		FIRMicRecord.Length = 0;     	// not used
		FIRMicRecord.Coeff = NULL; 	// not used
		// These are the only pointers used in the structure 
		//	for FIR_PreemphasisFIR
		FIRMicRecord.Delay =  &FIRMicTaps[sizeof(FIRMicTaps)-2];
		for (i = 0; i < sizeof(FIRMicTaps); i++) FIRMicTaps[i] = 0;
#ifdef MIC_CLEAN
		MIC_reset();
#endif
	}
	
	AUDIO_energyInit(&LeftInputEnergy, 1);
	AUDIO_energyInit(&RightInputEnergy, 1);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
