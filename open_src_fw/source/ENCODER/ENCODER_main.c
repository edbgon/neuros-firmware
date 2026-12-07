/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides encoder interface handle.
///
/// <B>REVISION</B>
/// @li 12/13/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../coder/coder.h"
#include "encoder.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/
#pragma DATA_SECTION( frameCounter, ".encoder_global")
#pragma DATA_SECTION( pDstLeft, 	".encoder_global")
#pragma DATA_SECTION( pDstRight, 	".encoder_global")
static USHORT 	frameCounter;
static int * 	pDstLeft;
static int * 	pDstRight;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(ENCODER_main, ".encoder_code")
///
/// Function fetches next available encoder input upon PCM data arrival. 
/// All encoders share this same pipe interface although they might use 
/// different sized pipes.
///
/// @return
///			Writable pipe frame if available, otherwise NULL.
///
int * ENCODER_main(void)
{
	PIPE_Obj * 	pipe = &Encoder.pipe;
	
	if(Encoder.flag & ENC_PIPE_WRITENEXT_PENDING)
	{
		PIPE_writeNext(pipe);
		Encoder.flag &= ~ENC_PIPE_WRITENEXT_PENDING;
		
		if(SEM_count(SEM_coder) == 0) SEM_post(SEM_coder);
	}
	
	if( PIPE_writeFrameNum(pipe) )
	{
		Encoder.flag |= ENC_PIPE_WRITENEXT_PENDING;
		return pipe->WrFrame.Frame;
	}
	
	if(SEM_count(SEM_coder) == 0) SEM_post(SEM_coder);
	return NULL;	
}


#pragma CODE_SECTION(ENCODER_getInputBuf, ".encoder_code")
///
/// Function fetches next available encoder input buffer.
///
/// @return
///			TRUE if buffer is available, otherwise FALSE.
///
BOOL ENCODER_getInputBuf(int ** left, int ** right)
{
	if( 0 == frameCounter )
	{
		pDstLeft  = Pcm.encode();
		pDstRight = pDstLeft + ENCODER_PIPE_FRAMELEN/2;
		if( NULL == pDstLeft )
		{
			// Second attempt failed, encoder can not keep up, 
			// out of sync.
			*left  = NULL;
			*right = NULL;
			return FALSE;
		}
		else frameCounter++;
	}

	*left = pDstLeft;
	*right = pDstRight;	
	return TRUE;
}


#pragma CODE_SECTION(ENCODER_putInputBuf, ".encoder_code")
///
/// Function advances encoder input buffer.
///
void ENCODER_putInputBuf(void)
{
	if(frameCounter++ >= ENCODER_PIPE_FRAMELEN/PCM_PIPE_FRAMELEN)
	{
		pDstLeft  = Pcm.encode();
		pDstRight = pDstLeft + ENCODER_PIPE_FRAMELEN/2;
		if(NULL == pDstLeft) frameCounter = 0;
		else frameCounter = 1;
	}
	else
	{
		pDstLeft += PCM_PIPE_FRAMELEN/2;
		pDstRight+= PCM_PIPE_FRAMELEN/2;
	}
}

#pragma CODE_SECTION(ENCODER_resetInputBuf, ".encoder_code")
///
/// Function resets encoder input buffer.
///
void ENCODER_resetInputBuf(void)
{
	frameCounter = 0;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
