/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides OGG decoder media data access handle.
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
#include "vorbis/OGGV_ogg.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/

#pragma CODE_SECTION(DECODER__oggRead, ".ogg_code")
///
/// Function serves as the OGG decoder media access handle. 
///
/// @param pDst
///			Destination data pointer.
/// @param strmLen
///			Number of requested data in words.
/// @return
/// 		Number of data read in words.
///
unsigned long DECODER__oggRead(unsigned short *pDst, unsigned long strmLen)
{
	//!!!
	// Assuming the request length is never bigger than 0x0ffff.
	unsigned short dataLen;
	
	dataLen = DECODER_getData((int *)pDst, Audio.fptr, strmLen);
	Audio.fptr += dataLen;
	return (unsigned long)dataLen;
}			


#pragma CODE_SECTION(DECODER_seek, ".ogg_code")
///
/// Function seeks to set up Ogg media pointer.
///
/// @param offset
///			Target media offset.
/// @return
/// 		0 if seeked, 1 if not. (NOT USED)
///
int DECODER_seek(unsigned long offset)
{
	Audio.fptr = offset;
	return 0;
}

#pragma CODE_SECTION(DECODER__oggmedia, ".ogg_code")
///
/// Function serves as the OGG decoder media access task handle. 
///
/// @return
/// 		Always return 0OGG is responsible to post coder task as needed.
///
USHORT DECODER__oggmedia(void)
{
	OGGV_demux(&Decoder);
	return 0;
}
	
/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

