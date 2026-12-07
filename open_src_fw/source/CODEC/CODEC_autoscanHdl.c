/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provide Codec PCM handles for autoscan mode.
///
/// <B>REVISION</B>
/// @li 12/16/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "codec.h"
#include "codec_assert.h"
#include "../audio/audio.h"
#include "../tuner/tuner.h"
#include "../fmxmit/xmit_inc.h"
#include "../autoscan/autoscan.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
extern st_AUTOSCAN    AutoscanGlobals;

#pragma DATA_SECTION(leftChannel,  ".autoscan_global")
#pragma DATA_SECTION(rightChannel, ".autoscan_global")
static int * leftChannel;
static int * rightChannel;

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(CODEC_autoscanPcmPut, ".autoscan_code")
///
/// Function serves as the autoscan PCM data put handle.
///
/// @param pcmBuf
///			PCM data buffer.
/// @param len
///			Pending PCM data length in words.
///
void CODEC_autoscanPcmPut(int * pcmBuf, int len)
{
	unsigned int i;
	int *		 pSrcLeft;
	int *		 pSrcRight;
	int *		 pDstLeft;
	int *		 pDstRight;
	int			 dataLen = len/2;
	
	pSrcLeft  = leftChannel;
	pSrcRight = rightChannel;
	pDstLeft  = pcmBuf;
	pDstRight = pcmBuf + dataLen;
	
	AutoscanGlobals.pLeftInput = pDstLeft;
	AutoscanGlobals.pRightInput = pDstRight;

	for (i = 0; i < dataLen; i++)
	{
		FIRDeemphasisLeftTaps[0] = *pSrcLeft++;
		FIRDeemphasisRightTaps[0] = *pSrcRight++;
	
		// apply demphasis filter
		*pDstLeft++  = TUNER_deemphasisFIR(&FIRDeemphasisLeft);
		*pDstRight++ = TUNER_deemphasisFIR(&FIRDeemphasisRight);
	}
	
	AUTOSCAN_genMetrics(&AutoscanGlobals);
}

#pragma CODE_SECTION(CODEC_autoscanPcmGet, ".autoscan_code")
/// 
/// Function serves as the autoscan PCM data get handle.
///
/// @param pcmBuf
///			PCM data buffer.
/// @param len
///			Available PCM data length in words.
///
void CODEC_autoscanPcmGet(int * pcmBuf, int len)
{
	leftChannel  = pcmBuf;
	rightChannel = pcmBuf + len/2;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
