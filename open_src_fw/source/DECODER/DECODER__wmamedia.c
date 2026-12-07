/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides WMA decoder media data access handle.
///
/// <B>REVISION</B>
/// @li 12/03/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../message/message.h"
#include "../codec/codec.h"
#include "../audio/audio.h"
#include "../iface/wmadec.h"
#include "../coder/coder.h"
#include "decoder.h"

#ifdef WMA_SUPPORT
/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DECODER__wmamedia, ".wma_code")
///
/// Function serves as the WMA decoder media access task handle. 
///
/// @return
/// 		Data length in words that are added into bitstream.
///
USHORT DECODER__wmamedia(void)
{
	USHORT * 		pDst;
	USHORT	 		strmLen;
	USHORT	 		dataLen = 0;
	
	BITSTRM_pack(Decoder.inputBitstrm);
	strmLen = BITSTRM_numWordsFree(Decoder.inputBitstrm); 
	
	if( (strmLen > READ_THRESHOLD_WMA) )
	{
		// Fetch start offset.
		Audio.fptr = wmadecode.endOfDataFileAdr;
		
		pDst = (unsigned short *)BITSTRM_writePtr(Decoder.inputBitstrm);
		dataLen = DECODER_getData((int*)pDst, Audio.fptr, strmLen);
		Audio.fptr += dataLen;
#ifdef WMA_OWN
		/* bobris: the stream now ends here (our glue does not count it) */
		wmadecode.endOfDataFileAdr = Audio.fptr;
#endif
		/* Add to decoder bitstream object. */
		BITSTRM_add(Decoder.inputBitstrm, dataLen);  
	}	
	
	if(SEM_count(SEM_subcoder) == 0) SEM_post(SEM_subcoder);
	
	return dataLen;	
}
#endif
	
/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
