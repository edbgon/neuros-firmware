/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides WMA decoder handle.
///
/// <B>REVISION</B>
/// @li 12/03/2003 M.GAO	<br>
///     Initial creation.
/// @li 03/31/2004 M.GAO	<br>
///		Globally check media seek flag to support A/B mode.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../message/message.h"
#include "../codec/codec.h"
#include "../coder/coder.h"
#include "../iface/wmadec.h"
#include "decoder.h"

#ifdef WMA_SUPPORT
/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
extern void Deinterleave(int *inOut, int, int);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
#ifdef WMA_OWN	/* bobris: our decoder: the input in the closed library's IDATA room */
#pragma DATA_SECTION(wmaBitstreamData, ".wma_idata")
#else
#pragma DATA_SECTION(wmaBitstreamData, ".wma_data")
#endif
Uns wmaBitstreamData[WMA_INPUT_BUFFER_SIZE];

#pragma DATA_SECTION(SRAMPP, ".wma_data")
SramPP_Obj SRAMPP;

#ifndef WMA_OWN	/* bobris: our decoder hands its frames to SRAMPP itself */
#pragma DATA_SECTION(leftRight,"leftrightsect")
int leftRight[4096];
#endif

unsigned long 	wmaFastFwdLen;

// ------------------------------------------------------------------------
// Referencing and using of the following globals from TI's library is just
// my wild guess now without looking any document, needs to be tested out!!! 
// ----------------------------------------------------------MG. 12/09/2003.
extern int seekMode;
extern unsigned long g_ErrorRetryPos;

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DECODER__wma, ".wma_code")
///
/// Function serves as the WMA decoder data output task handle.
///
/// @return 
///			FALSE if more data is needed, otherwise TRUE;
///			NOTE: this data ouput task always returns TRUE.
///
BOOL DECODER__wma(void)
{
	PIPE_Obj * 		pipe = &Decoder.pipe;
	int				error = DECODE_NO_ERROR;
	ULONG			tmpUL;
	
	// Try to decode as long as output pipe is open.
   	while( PIPE_writeFrameNum(pipe) ) 
   	{	   	
   		if ( Decoder.flag & (DEC_FFWD|DEC_FRWD) )
		{
			if(0== SEM_count(SEM_subcoder)) SEM_post(SEM_subcoder);
		}

  		error = DECODE_decode(	Decoder.decode, 
								Decoder.decodeBitstrm, 
								(Int *)pipe->WrFrame.Frame );
		DECODE_getStatus(Decoder.decode, &Decoder.status);
		
		if (error == DECODE_NO_ERROR)
		{
			// no error, so output the data, prepare for the next write as well. 
			PIPE_writeNext(pipe);
			
			//if ( Decoder.status.bitRate ) 
			if(Decoder.averageWordRate)
			{
				// (wordsize*2)/(bitrate/8)
				//tmpUL = (wmadecode.startOfDataFileAdr-FIRST_PACKET_OFFSET)
				//			/(Decoder.status.bitRate>>4); 
				tmpUL = 0;
				if(wmadecode.startOfDataFileAdr > Decoder.firstPacketOffset)
					tmpUL = (wmadecode.startOfDataFileAdr-Decoder.firstPacketOffset)/
							Decoder.averageWordRate;
				if ( Audio.playtime != tmpUL )
				{
					Audio.playtime = tmpUL;
					mMSG_send(sysMsgQ, SYS_MSG_ID, SAUDIOTIME_UPDT, DONTCARE, 0);
				}
			}
			
		}
		else if(error == DECODE_ERROR)	
		{
			// Error, resync on the next call. Note that the output 
			// pipe frame is kept for next decoding attempt. 
		   	SCRYPT_reset(Decoder.decrypt);
			DECODE_reset(Decoder.decode);					
			BITSTRM_reset(Decoder.inputBitstrm); 
		}
		else if(error == DECODE_NO_DATA)
		{
			if(0 == SEM_count(SEM_subcoder)) SEM_post(SEM_subcoder);
			break;
		}
	}	
	
	return TRUE;	
}
     
     
#pragma CODE_SECTION(DECODER__wmatask, ".wma_code")
///
/// Function serves as the WMA decoder task handle.
///
/// @return 
///			FALSE if more data is needed, otherwise TRUE;
///
BOOL DECODER__wmatask(void)
{
	// Try to decode as long as output buffer is available.
   	while( sramPP_isWritable( &SRAMPP ) ) 
   	{	
		BITSTRM_pack(Decoder.decodeBitstrm); 
		if ( Decoder.flag & (DEC_FFWD|DEC_MEDIASEEK) )
		{
			seekMode = 1;
			if(Decoder.flag & DEC_MEDIASEEK)
			{
				g_ErrorRetryPos = Audio.offset<<1;
				Decoder.flag &= ~DEC_MEDIASEEK;
			}
			else g_ErrorRetryPos += wmaFastFwdLen;
			Decoder.flag &= ~DEC_FFWD;
		}
		else if ( Decoder.flag & DEC_FRWD )
		{
			seekMode = -1;
			g_ErrorRetryPos -= wmaFastFwdLen;
			Decoder.flag &= ~DEC_FRWD;
		}
		WMA_task();	
	}
	BITSTRM_pack(Decoder.decodeBitstrm); 
	return TRUE;
	
}     
#endif

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
