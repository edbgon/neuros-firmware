/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides decoder interface handle.
///
/// <B>REVISION</B>
/// @li 11/05/2003 M.GAO	<br>
///     Initial creation.
///	@li 01/15/2004 M.GAO	<br>
///		Send SENDOFMUSIC message to child UI to properly shut down
///		pop up window if there is any.
/// @li 03/04/2004 M.GAO	<br>
///		Use coder flag to denote EOF to prevent decoder flag corruption, 
///		decoder flag is normally only used from DECODER task, while F_CODER_DEC_EOF
///		can be used from media task.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../coder/coder.h"
#include "decoder.h"


/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DECODER_main, ".decoder_code")
///
/// Function fetches decoder output upon PCM request. All decoders share this
/// same pipe interface although they might use different sized pipes.
///
/// @return
///			Readable pipe frame if data is available, otherwise NULL.
///
int * DECODER_main(void)
{
	PIPE_Obj * 	pipe = &Decoder.pipe;
	
	if(Decoder.flag & DEC_PIPE_READNEXT_PENDING)
	{
		PIPE_readNext(pipe);
		Decoder.flag &= ~DEC_PIPE_READNEXT_PENDING;
		
		if(SEM_count(SEM_coder) == 0) SEM_post(SEM_coder);
	}
	
	if( PIPE_readFrameNum(pipe) )
	{
		Decoder.flag |= DEC_PIPE_READNEXT_PENDING;
		return pipe->RdFrame.Frame;
	}
	else if(Coder.flag & F_CODER_DEC_EOF)
	{
		if(!(Coder.flag&F_CODER_DEC_EOF_POSTED))
		{
			Coder.flag |= F_CODER_DEC_EOF_POSTED;
			mMSG_send(sysMsgQ, SYS_MSG_ID, SAUDIOCTL, AI_STOP, SYS_FOREVER);
			mMSG_send(uiChildMsgQ, SYS_MSG_ID, SENDOFMUSIC, DONTCARE, SYS_FOREVER);
		}
		return NULL;
	}
	
	if(SEM_count(SEM_coder) == 0) SEM_post(SEM_coder);
	return NULL;	
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
