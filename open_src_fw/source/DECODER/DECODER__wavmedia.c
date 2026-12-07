/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides WAV decoder media data access handle.
///
/// <B>REVISION</B>
/// @li 11/05/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../message/message.h"
#include "../codec/codec.h"
#include "../audio/audio.h"
#include "decoder.h"

#ifdef WAV_SUPPORT
/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
extern unsigned long wvReadPtr;
extern unsigned long wvEndOfReadPtr;

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DECODER__wavmedia, ".wav_code")
///
/// Function serves as the WAV decoder media access task handle. 
///
/// @return
/// 		Data length in words that are added into bitstream.
///
USHORT DECODER__wavmedia(void)
{
	USHORT * 		pDst;
	USHORT	 		strmLen;
	USHORT	 		dataLen = 0;
	
	BITSTRM_pack(Decoder.inputBitstrm);
	strmLen = BITSTRM_numWordsFree(Decoder.inputBitstrm); 
	
	if( (strmLen > READ_THRESHOLD_WAV) )
	{
		Audio.fptr = wvEndOfReadPtr;
		pDst = (unsigned short *)BITSTRM_writePtr(Decoder.inputBitstrm);
		dataLen = DECODER_getData((int*)pDst, Audio.fptr, strmLen);
		Audio.fptr += dataLen;
		wvEndOfReadPtr = Audio.fptr;
		
		/* Add to decoder bitstream object. */
		BITSTRM_add(Decoder.inputBitstrm, dataLen);  
	}	
	return dataLen;	

}
#endif
	
/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
