/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to set up OGG decoder data input.
///
/// <B>REVISION</B>
/// @li 12/05/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_assert.h"
#include "../codec/codec.h"
#include "../coder/coder.h"
#include "decoder.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DECODER__oggfirst, ".ogg_code")
///
/// Function check to set up OGG decoder input bit stream.
///
/// @return
///			TRUE if valid OGG stream is found, otherwise FALSE.
///
BOOL DECODER__oggfirst( void )
{
	OGGV_first(&Decoder);
	DECODER__ogg();
	if(Decoder.status.isValid)	
	{
		PCM_samplerateChanged();
		Pcm.sampleRate = Decoder.status.sampleRate;
		// Reset bookmark.
		if(Audio.offset)
		{
			Decoder.flag |= DEC_FFWD|DEC_MEDIASEEK;
		}
		return TRUE;
	}	
	return FALSE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
