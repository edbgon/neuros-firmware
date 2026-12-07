/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provide Codec PCM handles for normal FM tuner mode.
///
/// <B>REVISION</B>
/// @li 11/26/2003 M.GAO	<br>
///     Initial creation.
///	@li 07/15/2004 M.GAO	<br>
///		Turn off EQ while FM recording due to the MIPS limit.
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "codec.h"
#include "codec_assert.h"
#include "../audio/audio.h"
#include "../audio/audio_eq.h"
#include "../tuner/tuner.h"
#include "../fmxmit/xmit_inc.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/
int * leftChannel;
int * rightChannel;

/*-- GLOBAL DATA ------------------------------------------------------------*/
extern st_AUDIOENERGY LeftInputEnergy;
extern st_AUDIOENERGY RightInputEnergy;

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(CODEC_tunerPcmPut, ".tuner_code")
///
/// Function serves as the FM radio PCM data put handle.
///
/// @param pcmBuf
///			PCM data buffer.
/// @param len
///			Pending PCM data length in words.
///
void CODEC_tunerPcmPut(int * pcmBuf, int len)
{
	unsigned int i;
	int			 dataLen = len/2;
	int *		 pSrcLeft;
	int *		 pSrcRight;
	int *		 pDstLeft;
	int *		 pDstRight;
	int *        pEncDstLeft;
	int *        pEncDstRight;
	
	pSrcLeft  = leftChannel;
	pSrcRight = rightChannel;
	pDstLeft  = pcmBuf;
	pDstRight = pcmBuf + dataLen;
	
	if(COP_FM_RECORD&Pcm.codecMode)
	{
		if(FALSE == ENCODER_getInputBuf(&pEncDstLeft, &pEncDstRight))
		{
			// Encoder can not catch up.
			asm(" nop");
		}
	}
	else pEncDstLeft = NULL;

	for (i = 0; i < dataLen; i++)
	{
		FIRDeemphasisLeftTaps[0] = *pSrcLeft++;
		FIRDeemphasisRightTaps[0] = *pSrcRight++;
		// apply demphasis filter
		*pDstLeft = TUNER_deemphasisFIR(&FIRDeemphasisLeft);
		*pDstRight = TUNER_deemphasisFIR(&FIRDeemphasisRight);
		
		if(pEncDstLeft)
		{
			*pEncDstLeft++  = *pDstLeft;
			*pEncDstRight++ = *pDstRight;
			LeftInputEnergy.pFrame  = pDstRight;
			RightInputEnergy.pFrame = pDstLeft;
			AUDIO_energy(&LeftInputEnergy);
			AUDIO_energy(&RightInputEnergy);
		}		
		
		pDstLeft++;
		pDstRight++;
	}
	
	if(pEncDstLeft)	ENCODER_putInputBuf();
	else
	{					
		AEQ_apply(0, pcmBuf, PCM_CHANNEL_BUFLEN);
		pcmBuf += dataLen;
		AEQ_apply(1, pcmBuf, PCM_CHANNEL_BUFLEN);
	}
}

#pragma CODE_SECTION(CODEC_tunerPcmGet, ".tuner_code")
/// 
/// Function serves as the FM radio PCM data get handle.
///
/// @param pcmBuf
///			PCM data buffer.
/// @param len
///			Available PCM data length in words.
///
void CODEC_tunerPcmGet(int * pcmBuf, int len)
{
	leftChannel  = pcmBuf;
	rightChannel = pcmBuf + len/2;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
