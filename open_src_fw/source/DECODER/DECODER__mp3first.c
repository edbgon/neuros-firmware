/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to set up mp3 decoder data input.
///
/// <B>REVISION</B>
/// @li 11/05/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../codec/codec.h"
#include "../coder/coder.h"
#include "decoder.h"
#include "gapless.h"				// bobris: gapless MP3

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DECODER__mp3first, ".mp3_code")
///
/// Function check to set up mp3 decoder input bit stream.
///
/// @return
///			TRUE if valid MP3 sync is found, otherwise FALSE.
///
BOOL DECODER__mp3first( void )
{
	USHORT    strmLen;
	extern unsigned short mp3Drop;

	// bobris gapless: every normal MP3 track start.
	Gapless.state = GAP_IDLE;
	mp3Drop = 0;
	//USHORT *  pDst;
	
	/* Locate first available frame sync. */
	//while(1)
	{		
		/* This will cause potential reentry problem in media task!		
		BITSTRM_pack(Decoder.inputBitstrm);
		strmLen = BITSTRM_numWordsFree(Decoder.inputBitstrm); 		
		pDst = (unsigned short *)BITSTRM_writePtr(Decoder.inputBitstrm);
		strmLen = DECODER_getData((int*)pDst, strmLen);
		
		// Is data available?
		if(strmLen == 0) break;
		
		// Add to decoder bitstream object.
		BITSTRM_add(Decoder.inputBitstrm, strmLen);  
		*/
		
		BITSTRM_pack(Decoder.decodeBitstrm);
		strmLen = BITSTRM_numDataWords(Decoder.decodeBitstrm); 
		if(strmLen > 32)
		{
			if( DECODER__mp3findSync(&Decoder, 0) == 0 ) 
			{
				PCM_samplerateChanged();
				Pcm.sampleRate = Decoder.status.sampleRate;
				// Initialize status frameSize, which will then be used
		 		// in DECODER__mp3 to determine if enough data is
		 		// available in input bitstream.
				Decoder.status.frameSize = MAX_INPUT_FRAME_SIZE;
				mp3FastFwdLen = 5L*Decoder.status.bitRate>>4;
				
				BITSTRM_pack(Decoder.decodeBitstrm); 
				strmLen = BITSTRM_numDataWords(Decoder.decodeBitstrm); 
				Decoder.firstPacketOffset = Audio.fptr - strmLen;
				
				Decoder.averageWordRate = 
		 			(Audio.file.size-Decoder.firstPacketOffset)/(Audio.duration+1);
				if(0 == Decoder.averageWordRate) 
					Decoder.averageWordRate = Decoder.status.bitRate>>4;
				
				if(Audio.offset)
				{
					Decoder.flag |= DEC_FFWD|DEC_MEDIASEEK;
					DECODER__mp3();
				}
				return TRUE;
			}
		}
	}	
	// Return FALSE if sync is not found, coder will keep calling this routine
	// until sync is found or media has been gone through completely.
	return FALSE;
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
