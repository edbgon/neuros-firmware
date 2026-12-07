/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides coder task handle.
///
/// <B>REVISION</B>
/// @li 11/05/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "coder.h"


/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

st_CODER Coder;

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(CODER_main, ".coder_code")
///
/// Function serves as the encoder/decoder task handle. 
///
void CODER_main(void)
{
	while(1)
	{
		SEM_pend(SEM_coder, SYS_FOREVER);
		SEM_reset(SEM_coder, 0);
		// Initialize coder.
		// Decoder: decoder to find the first sync.
		// Encoder: ?
		if(F_CODER_SETIDLE & Coder.flag) SEM_post(SEM_coderIdle);
		else if( Coder.init )
		{
			if(TRUE == Coder.init()) 
			{
				Coder.init = NULL;
				CODEC_unmute();
			}
			else SEM_post(SEM_media);
		}
		else if(FALSE == Coder.coder())
		{
			if(SEM_count(SEM_media) < 2) 	  SEM_post(SEM_media);
		}
	}
}


#pragma CODE_SECTION(CODER_waitDecoderIdle, ".decoder_code")
///
/// Function waits till decoder is idle.
///
void CODER_waitDecoderIdle(void)
{
	Coder.flag |= F_CODER_SETIDLE;
	SEM_reset(SEM_subcoderIdle, 0);
	SEM_post(SEM_subcoder);
	SEM_pend(SEM_subcoderIdle, SYS_FOREVER);
	
	SEM_reset(SEM_coderIdle, 0);
	SEM_post(SEM_coder);
	SEM_pend(SEM_coderIdle, SYS_FOREVER);
	
	SEM_reset(SEM_mediaIdle, 0);
	SEM_post(SEM_media);
	SEM_pend(SEM_mediaIdle, SYS_FOREVER);
}


#pragma CODE_SECTION(CODER_waitEncoderIdle, ".encoder_code")
///
/// Function waits till encoder is idle.
///
void CODER_waitEncoderIdle(void)
{
	Coder.flag |= F_CODER_ENCODER_SETIDLE;
	SEM_reset(SEM_coderIdle, 0);
	SEM_post(SEM_coder);
	SEM_pend(SEM_coderIdle, SYS_FOREVER);
	
	SEM_reset(SEM_mediaIdle, 0);
	SEM_post(SEM_media);
	SEM_pend(SEM_mediaIdle, SYS_FOREVER);
}


#pragma CODE_SECTION(CODER_submain, ".decoder_code")
///
/// Function serves as the sub decoder task handle. 
///
void CODER_submain(void)
{
	while(1)
	{
		SEM_pend(SEM_subcoder, SYS_FOREVER);
		SEM_reset(SEM_subcoder, 0);
		
		if(Coder.subcoderInit)
		{
			if((F_CODER_SETIDLE&Coder.flag)) SEM_post(SEM_subcoderIdle);
			else
			{
				if(TRUE == Coder.subcoderInit()) 
				{
					Coder.subcoderInit = NULL;
				}
				else SEM_post(SEM_media);
			}
		}
		else
		{
			// Following code has to be like this, in case Coder.idle flag is
			// set during subcoder task is active. 
			if(!(F_CODER_SETIDLE&Coder.flag)) Coder.subcoder();
			// Do NOT optimize this code out.
			if( (F_CODER_SETIDLE&Coder.flag)) SEM_post(SEM_subcoderIdle);
		}
	}
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
