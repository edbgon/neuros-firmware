/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides MP3 decoder handle.
///
/// <B>REVISION</B>
/// @li 11/05/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/09/2004 M.GAO	<br>
///		Reset the fastforward length to support VBR files.
/// @li 02/17/2004 M.GAO	<br>
///		Fastforward/rewind file pointer shall be adjusted from current
///		read pointer not the end pointer.
/// @li 03/11/2004 M.GAO	<br>
///		Use decoder status only when status is valid.
/// @li 03/31/2004 M.GAO	<br>
///		Added AB repeat support.
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../message/message.h"
#include "../codec/codec.h"
#include "../coder/coder.h"
#include "decoder.h"
#include "gapless.h"				// bobris: gapless MP3


/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
// Reserved data length for safe to support variable bit rate file to prevent
// bitstream overflow.
#define VBR_RESERVED_FORSAFE 0x50

///
/// Number of frame syncs for one time of fwd/rwd. 
#define FRWD_FSYNC_STEP	(80)

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

///
/// This global is used to fill the gap between subbandWorkspace1 and subbandWorkspace2,
/// because subbandWorkspace1 and subbandWorkspace2 must be aligned 2048 boundary.
#ifndef MP3_OWN		/* bobris: TI's decoder only (MP3=own: our decoder has no such needs) */
#pragma DATA_SECTION(_mp3DummyPad, "mp3_dummy_pad")
int _mp3DummyPad[1024];
#endif

#pragma DATA_SECTION(mp3BitstreamData, "mp3_bitstream_data")
Uns mp3BitstreamData[INPUT_BUFFER_SIZE];

unsigned long  mp3EndOfReadPtr;
unsigned long  mp3ReadPtr;
unsigned short mp3Silence;
unsigned long  mp3FrameIdx;
unsigned long  mp3FastFwdLen;
unsigned short mp3Drop;			// bobris gapless: decoded frames still to drop
extern unsigned long  mp3GapOldEnd, mp3GapNewStart;
extern unsigned short mp3GapDrop;

#ifdef MP3_CPUMETER
/* bobris: test build (TEST=mp3cpu): the elapsed-time display shows the time
   spent in DECODE_decode per second of audio, in percent, as seconds
   (0:45 = 45 %, 1:40 = 100 %). Works with TI's decoder and ours. */
#include <clk.h>
static unsigned long cpuTotal, cpuSamples, cpuLoad;
#endif

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DECODER__mp3, ".mp3_code")
///
/// Function serves as the mp3 decoder task handle.
///
/// @return 
///			FALSE if more data is needed, otherwise TRUE;
///
BOOL DECODER__mp3(void)
{
	PIPE_Obj * 		pipe = &Decoder.pipe;
	int				error = DECODE_NO_ERROR;
	int				dataLength, newDataLength;
	BOOL			ret = TRUE;
	unsigned long	tmpUL = Audio.playtime;
	
	// Try to decode as long as output pipe is open.
   	while( PIPE_writeFrameNum(pipe) ) 
   	{	
		BITSTRM_pack(Decoder.decodeBitstrm); 
		dataLength = BITSTRM_numDataWords(Decoder.decodeBitstrm);            	
  	
	  	// is there enough data to be decoded?
	  	if( dataLength < INPUT_BUFFER_SIZE - READ_THRESHOLD ) ret = FALSE;
	   	
	   	if( dataLength < (Decoder.status.frameSize + VBR_RESERVED_FORSAFE) )
	   	{    
	      	// NO. data not enough yet, bring up media task. 
	      	return ret;   	  	
	   	}
   		
		// bobris gapless: the old file is used up; start the next track here
		// without stopping the audio (no seeking until then).
		if(GAP_SWITCHED == Gapless.state)
		{
			Decoder.flag &= ~(DEC_FFWD|DEC_FRWD);
			if(mp3ReadPtr >= mp3GapOldEnd)
			{
				DECODE_reset(Decoder.decode);	// no reservoir/filter state from the old file
				mp3ReadPtr = mp3GapNewStart + (mp3ReadPtr - mp3GapOldEnd);
				mp3FrameIdx = 0;
				tmpUL = 0;
				Decoder.firstPacketOffset = mp3GapNewStart;
				Decoder.averageWordRate = (Audio.file.size - mp3GapNewStart)/(Gapless.duration + 1);
				if(0 == Decoder.averageWordRate) Decoder.averageWordRate = Decoder.status.bitRate>>4;
				mp3Drop = mp3GapDrop;
				Gapless.state = GAP_IDLE;
				mMSG_send(uiParentMsgQ, SYS_MSG_ID, SGAPLESSTRACK, DONTCARE, 0);
			}
		}

		// YES. valid data detected, prepare to decode.			
		if ( Decoder.flag & (DEC_FFWD|DEC_FRWD|DEC_MEDIASEEK) )
		{
			//BITSTRM_remove(Decoder.decodeBitstrm, dataLength);	
			//BITSTRM_pack(Decoder.decodeBitstrm); 		
			BITSTRM_reset(Decoder.decodeBitstrm); 
			if(Decoder.flag & DEC_MEDIASEEK) 
			{
				mp3ReadPtr = Audio.offset;
				DECODE_reset(Decoder.decode);
				Decoder.flag &= ~DEC_MEDIASEEK;
			}
			else
			{
				if(Decoder.flag & DEC_FFWD) mp3ReadPtr += mp3FastFwdLen;
				else if(mp3ReadPtr>mp3FastFwdLen+Decoder.firstPacketOffset)
					mp3ReadPtr -= mp3FastFwdLen;
				else
				{	
					// Send silence to get rid of the noise.
					mp3Silence = 8;
					mp3ReadPtr = Decoder.firstPacketOffset;				
				}
			}			
			mp3EndOfReadPtr = mp3ReadPtr;			
			Decoder.flag &= ~(DEC_FFWD|DEC_FRWD);
			ret = FALSE;
			
			tmpUL = 0;
			if(mp3ReadPtr > Decoder.firstPacketOffset)       
				tmpUL = (mp3ReadPtr-Decoder.firstPacketOffset)/Decoder.averageWordRate;			
			
			mp3FrameIdx = (tmpUL*(Decoder.status.sampleRate/36))>>4;
			break;
		}
		else
		{	
			if(mp3Silence)
			{
				GEN_zeroOut((UINT16*)pipe->WrFrame.Frame, MP3_PIPE_FRAMELEN);
				mp3Silence--;
			}
			else
			{	
				// decode the bitstream 
#ifdef MP3_CPUMETER
				unsigned long cpuT = CLK_gethtime();
#endif
				error = DECODE_decode(	Decoder.decode, 
										Decoder.decodeBitstrm, 
										(Int *)pipe->WrFrame.Frame);
#ifdef MP3_CPUMETER
				cpuTotal += CLK_gethtime() - cpuT;
#endif
				
				BITSTRM_pack(Decoder.decodeBitstrm); 
				newDataLength = BITSTRM_numDataWords(Decoder.decodeBitstrm);        
				mp3ReadPtr += dataLength-newDataLength;
				
				if (error == DECODE_NO_ERROR)
				{				
					// Get decode status, which will be checked in codec data 
				 	// feed routine. 
					DECODE_getStatus(Decoder.decode, &Decoder.status);
					if(Decoder.status.isValid) 
					{
						unsigned long sampleRate = Decoder.status.sampleRate;
						Pcm.sampleRate = sampleRate;
						PCM_samplerateChanged();
						mp3FastFwdLen = 5L*Decoder.status.bitRate>>4;
					
						mp3FrameIdx++;
						tmpUL = (mp3FrameIdx<<4)/(sampleRate/36);
#ifdef MP3_CPUMETER
						{	/* every second of audio */
							unsigned long per = (unsigned long)CLK_countspms() * 10;	/* ticks for 1 % */
							cpuSamples += 576;
							if(per && cpuSamples >= sampleRate)
							{
								cpuSamples -= sampleRate;
								cpuLoad = cpuTotal / per;
								cpuTotal = 0;
							}
							tmpUL = cpuLoad;
						}
#endif
					}
				}
			}
		}
		
		// Any error detected?
		if (error == DECODE_NO_ERROR)
		{
			// bobris gapless: drop the new track's delay/Xing frames.
			if(mp3Drop) mp3Drop--;
			else PIPE_writeNext(pipe);
		}
		else if(error == DECODE_ERROR)	
		{
			// Error, resync on the next call. Note that the output 
			// pipe frame is kept for next decoding attempt. 
		   	SCRYPT_reset(Decoder.decrypt);
			DECODE_reset(Decoder.decode);					
			BITSTRM_reset(Decoder.inputBitstrm); 
		}
#ifdef MP3_OWN
		// bobris: our decoder (MP3_glue.c) gives NO_DATA when the whole next
		// frame is not in yet: let the media task read on.
		else if(dataLength == newDataLength)
		{
			ret = FALSE;
			break;
		}
#endif
		//else if (error == DECODE_NO_DATA){} 
	}	
	
	// Check to update time.
	if ( Audio.playtime != tmpUL )
	{
   		Audio.playtime = tmpUL;
      	mMSG_send(sysMsgQ, SYS_MSG_ID, SAUDIOTIME_UPDT, DONTCARE, 0);
   	} 			
	
	return ret;
}        


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
