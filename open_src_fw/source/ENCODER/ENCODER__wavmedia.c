/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides WAV encoder media data access handle.
///
/// <B>REVISION</B>
/// @li 12/12/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../codec/codec.h"
#include "../audio/audio.h"
#include "../coder/coder.h"
#include "encoder.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(ENCODER__wavmedia, ".wavr_code")
///
/// Function serves as the WAV encoder media access task handle. 
///
/// @return
/// 		Always return 0.
///
USHORT ENCODER__wavmedia(void)
{
	PIPE_Obj *	mediaPipe = &Encoder.mediaPipe;	
	
	while( PIPE_readFrameNum(mediaPipe))
	{
		if(0 == Encoder.encode.nested) 
		{
			if(0==ENCODER_putData(mediaPipe->RdFrame.Frame, ENCODER_MEDIA_PIPE_FRAMELEN))
			{
				//if(0==SEM_count(SEM_coder)) SEM_post(SEM_coder);
				break;
			}
		}
		PIPE_readNext(mediaPipe);
	}
	
	if(Coder.flag & F_CODER_ENCODER_DATAPENDING)
	{
		if(0==SEM_count(SEM_coder)) SEM_post(SEM_coder);
	}
	else if(Coder.flag & F_CODER_ENCODER_SETIDLE)
	{
		if(!(Coder.flag&F_CODER_ENCODER_IDLE)) 
			if(0==SEM_count(SEM_coder)) SEM_post(SEM_coder);
	}

	return 0;
}

	
/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
