/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to set up WMA decoder data input.
///
/// <B>REVISION</B>
/// @li 12/03/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_assert.h"
#include "../codec/codec.h"
#include "../coder/coder.h"
#include "../iface/wmadec.h"
#include "decoder.h"

#ifdef WMA_SUPPORT
/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
extern unsigned long wmaFastFwdLen;

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DECODER__wmainit, ".wma_code")
///
/// Function check to init WMA decoder input bit stream.
///
/// @return
///			TRUE if valid WMA stream header is found, otherwise FALSE.
///
BOOL DECODER__wmainit( void )
{
	USHORT    strmLen;
	
	BITSTRM_pack(Decoder.decodeBitstrm);
	strmLen = BITSTRM_numDataWords(Decoder.decodeBitstrm); 
	if(strmLen > WMA_MAX_INPUT_FRAME_SIZE)
	{
		// Decode to validate audio data and return status.
		WMA_task();
		DECODE_getStatus(Decoder.decode, &Decoder.status);
		BITSTRM_pack(Decoder.decodeBitstrm); 
		
		if(Decoder.status.isValid)
		{
		 	PCM_samplerateChanged();
			Pcm.sampleRate = Decoder.status.sampleRate;
			
		 	Decoder.averageWordRate = 
		 		(Audio.file.size-FIRST_PACKET_OFFSET)/(Audio.duration+1);
			if(0 == Decoder.averageWordRate) 
				Decoder.averageWordRate = Decoder.status.bitRate>>4;
		 	
		 	// Aligned on packet length boundary.
		 	wmaFastFwdLen  = 5L*(Decoder.status.bitRate>>4);
		 	wmaFastFwdLen /= Decoder.status.frameSize;
		 	wmaFastFwdLen *= Decoder.status.frameSize;
		 	Decoder.firstPacketOffset = FIRST_PACKET_OFFSET;
		 	
		 	// Seek to start offset.
		 	if(Audio.offset)
		 	{ 
		 		Decoder.flag |= DEC_FFWD|DEC_MEDIASEEK;
		 		DECODER__wmatask();
		 	}
		
		 	return TRUE;
		}
	}
	return FALSE;
}

#pragma CODE_SECTION(DECODER__wmafirst, ".wma_code")
///
/// Function bridges the WMA subcoder to main decoder handle.
///
/// @return
///			TRUE if subcoder has been inited, otherwise FALSE.
///
BOOL DECODER__wmafirst( void )
{
	if(Coder.subcoderInit) 	return FALSE;
	else 					return TRUE;
}
#endif

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
