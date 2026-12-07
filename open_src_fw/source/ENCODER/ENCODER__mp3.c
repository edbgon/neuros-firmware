/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the MP3 encoder.
///
/// <B>REVISION</B>
/// @li 12/12/2003 M.GAO	<br>
///     Initial creation.
/// @li 03/05/2004 M.GAO	<br>
///		Post cache task to check flag in case no data gets pushed into pipe
///		for the last time.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_assert.h"
#include "../codec/codec.h"
#include "../coder/coder.h"
#include "encoder.h"

/*-- LOCAL DEFINITIONS -------------------------------------------------------*/
#define RESERVED_SRAM_QFRAME		(0x1000/ENCODER_MEDIA_PIPE_FRAMELEN)

/*-- STATIC DATA -------------------------------------------------------------*/

/*-- GLOBAL DATA -------------------------------------------------------------*/
extern EncoderInputBitstream 	eib;
extern EncoderOutputBitstream 	eob;

#pragma DATA_SECTION( mprFrameIdx, 	  	".mpr_global")
unsigned long mprFrameIdx;

#pragma DATA_SECTION( mprWordCounter, 	".mpr_global")
unsigned short mprWordCounter;

#pragma DATA_SECTION(sram_frameQ, 		".mpr_global")
#pragma DATA_SECTION(sram_wrptr, 		".mpr_global")
#pragma DATA_SECTION(sram_rdptr, 		".mpr_global")
#pragma DATA_SECTION(sram_frameNum, 	".mpr_global")
#pragma DATA_SECTION(sram_noiseFrameNum,".mpr_global")
// Following to implement an SRAM queue.
ULONG	sram_frameQ;
short	sram_wrptr;
short	sram_rdptr;
short	sram_frameNum;
short	sram_noiseFrameNum;

#ifdef MPR_CPUMETER
/* bobris: test build (TEST=mprcpu): while recording MP3 the time display
   shows the time spent in PAProcess per second of audio, in percent, as
   seconds (0:45 = 45 %, 1:40 = 100 %). Works with TI's encoder and ours. */
#include <clk.h>
#pragma DATA_SECTION(cpuTotal, ".mpr_global")
#pragma DATA_SECTION(cpuSamples, ".mpr_global")
#pragma DATA_SECTION(cpuLoad, ".mpr_global")
static unsigned long cpuTotal, cpuSamples, cpuLoad;

/* outside the overlay: TI's encoder leaves its code window almost full */
#pragma CODE_SECTION(mprMeter, ".sram0_resident")
static void mprMeter(int stop)
{
	static unsigned long t0;
	if(!stop) { t0 = CLK_gethtime(); return; }
	cpuTotal += CLK_gethtime() - t0;
	cpuSamples += 576;
	if(cpuSamples >= 44100L)
	{	/* every second of audio */
		unsigned long per = (unsigned long)CLK_countspms() * 10;	/* ticks for 1 % */
		cpuSamples -= 44100L;
		if(per) cpuLoad = cpuTotal / per;
		cpuTotal = 0;
	}
}
#endif

/*-- FUNCTIONS ---------------------------------------------------------------*/
#pragma CODE_SECTION(ENCODER__mp3, ".mpr_code")
///
/// Function serves as the mp3 encoder task handle.
///
/// @return 
///		TRUE if media access is not required, otherwise FALSE.
///
BOOL ENCODER__mp3(void)
{
	int					ii;	
	ULONG				tmpUL;
	PIPE_Obj *			pipe      = &Encoder.pipe;
	PIPE_Obj *			mediaPipe = &Encoder.mediaPipe;	
	EncoderSideInfo * 	encode    = &Encoder.encode;
	
	// Encoder shutting down?
	if( Coder.flag & F_CODER_ENCODER_SETIDLE )
	{
		while( PIPE_writeFrameNum(mediaPipe) )
		{
			// Check queue to read.
			if(sram_frameNum != MAX_SRAM_QFRAME)
			{
				// Check to rewind. 
				if(sram_rdptr == ENCODER_SRAM_BUFLEN) sram_rdptr = 0;
				
				// Write to frame.
				GEN_rdSRAM(sram_frameQ + sram_rdptr,
						(USHORT *)mediaPipe->WrFrame.Frame,
						ENCODER_MEDIA_PIPE_FRAMELEN );

				sram_rdptr += ENCODER_MEDIA_PIPE_FRAMELEN;				
				sram_frameNum++;
				
				// validate frame.
				PIPE_writeNext(mediaPipe);
			}
			else
			{
				Coder.flag |= F_CODER_ENCODER_IDLE;
				Coder.flag &= ~F_CODER_ENCODER_DATAPENDING;
				if(0==SEM_count(SEM_cache)) SEM_post(SEM_cache);	
				break;
			}
		}	
		if(0==SEM_count(SEM_media)) SEM_post(SEM_media);	
		return TRUE;
	}
		
	if( PIPE_readFrameNum(pipe) ) 
	{	   
		// See comment in UI_PSF_record.
		if(encode->nested == 0)
		{
			// Throw away the first 200ms audio.
			if(Encoder.garbage)
			{
				Encoder.garbage--;
				PIPE_readNext(pipe);
				return TRUE;
			}
		
			mprFrameIdx++;
			tmpUL = mprFrameIdx*576/44100;
#ifdef MPR_CPUMETER
			tmpUL = cpuLoad;
#endif
			if ( Audio.duration != tmpUL )
			{
	   			Audio.duration = tmpUL;	   			
	    	  	mMSG_send(sysMsgQ, SYS_MSG_ID, SAUDIOTIME_UPDT, DONTCARE, 0);
		   	} 	
		}
		else 
		{
			if(encode->nested == 1)
			{
				encode->nested = 2;
				Encoder.garbage = THROW_AWAY_SAMPLES;
				// Now throw away buffered SRAM output.
				sram_frameNum += sram_noiseFrameNum;
				sram_rdptr += sram_noiseFrameNum*ENCODER_MEDIA_PIPE_FRAMELEN;
				if(sram_frameNum > MAX_SRAM_QFRAME) 
				{
					sram_frameNum = MAX_SRAM_QFRAME;
					sram_rdptr    = sram_wrptr;
				}			
			}
		}

		eib.inputWord = (int *)pipe->RdFrame.Frame;
	  	eib.numberOfInputWords = pipe->wFrameLen >> 1;
	
	#ifndef MONO
	  	eib.numberOfChannels = 2;
	#else
	  	eib.numberOfChannels = 1;
	#endif
		
		eib.consumedInput=0;
	    eob.outputWord=(int *)&encode->data[encode->data_start];
	
		eob.wordsProduced=0;	
	
#ifdef MPR_CPUMETER
		mprMeter(0);
	  	PAProcess(&eib, &eob);
		mprMeter(1);
#else
	  	PAProcess(&eib, &eob);
#endif
	
		// Check to release encoder pipe.
		if (eib.consumedInput)
		{
			PIPE_readNext(pipe);		
	   	} 

	   	// Check to write data back in media.
		if(eob.wordsProduced)
		{		
			mprWordCounter += eob.wordsProduced;		
			encode->data_start += eob.wordsProduced;
			
			ii = 0;
			while( mprWordCounter >= ENCODER_MEDIA_PIPE_FRAMELEN )
			{
				/* Is queue writable? */
				if( sram_frameNum )
				{
					// Check to rewind.
					if(sram_wrptr == ENCODER_SRAM_BUFLEN) sram_wrptr = 0;
	
					GEN_wrSRAM(	sram_frameQ + sram_wrptr, 
									(USHORT *)encode->data + ii,
									ENCODER_MEDIA_PIPE_FRAMELEN);
					
					sram_wrptr += ENCODER_MEDIA_PIPE_FRAMELEN;				
					sram_frameNum--;				
					ii += ENCODER_MEDIA_PIPE_FRAMELEN;
					mprWordCounter -= ENCODER_MEDIA_PIPE_FRAMELEN;
				}		
				else 			
				{
					// No frame left, simply return, note that boundary check
					// has been checked to make sure encoder output buffer 
					// won't be overflowed.
					if( encode->data_start > (OUTPUT_BUFFER_SIZE - MAX_PACKET) )
					{
						// Media write can NOT catch up. out of sync. 
						// Throw away data.
						asm(" nop");
						encode->data_start =
						mprWordCounter = 0;
						
						// Post media task to prevent dead lock. 
						if(0==SEM_count(SEM_media)) SEM_post(SEM_media);
					}
					break;
				}
			} // End of while.
			
			if( ii ) 
			{
				// Pack the encoder output buffer.
				memmove(	(int *)encode->data,
							(int *)encode->data + ii, 							 
							mprWordCounter );
				encode->data_start = mprWordCounter;		
			}
		} // End of if(eob.wordsProduced)
	}
		
	// Is there any free media frame?
	while( PIPE_writeFrameNum(mediaPipe) )
	{
		// Check queue to read.
		if(sram_frameNum < MAX_SRAM_QFRAME - RESERVED_SRAM_QFRAME)
		{
			// Check to rewind. 
			if(sram_rdptr == ENCODER_SRAM_BUFLEN) sram_rdptr = 0;
				
			// Write to frame.
			GEN_rdSRAM(sram_frameQ + sram_rdptr,
					(USHORT *)mediaPipe->WrFrame.Frame,
					ENCODER_MEDIA_PIPE_FRAMELEN );

			sram_rdptr += ENCODER_MEDIA_PIPE_FRAMELEN;				
			sram_frameNum++;
				
			// validate frame.
			PIPE_writeNext(mediaPipe);
			if(0==SEM_count(SEM_media)) SEM_post(SEM_media);
		}
		else 
		{	
			// Output buf empty now.
			Coder.flag &= ~F_CODER_ENCODER_DATAPENDING;
			return TRUE;
		}
	}
	
	Coder.flag |= F_CODER_ENCODER_DATAPENDING;
	return TRUE;
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
