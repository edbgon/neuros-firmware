/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the WAV encoder.
///
/// <B>REVISION</B>
/// @li 12/12/2003 M.GAO	<br>
///     Initial creation.
/// @li 03/05/2004 M.GAO	<br>
///		Post cache task to check flag in case no data gets pushed into pipe
///		for the last time.
/// @li 07/09/2004 M.GAO	<br>
///		Assign chunk size upfront to support streaming media players in case
///		file writing was interrupted and restored later on.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "../system/sys_assert.h"
#include "../codec/codec.h"
#include "../coder/coder.h"
#include "../ui/ui.h"
#include "encoder.h"

/*-- LOCAL DEFINITIONS -------------------------------------------------------*/

/*-- STATIC DATA -------------------------------------------------------------*/

/*-- GLOBAL DATA -------------------------------------------------------------*/
#pragma DATA_SECTION( SRC_buf, 		".wavr_global")
int SRC_buf[WAV_SRC_BUFLEN];
#pragma DATA_SECTION( FakeSRAM, 	".wavr_global")
int FakeSRAM[ENCODER_FSRAM_BUFLEN];

#pragma DATA_SECTION( wavrFrameIdx, ".wavr_global")
unsigned long wavrFrameIdx;

#pragma DATA_SECTION( wavrWordCounter, ".wavr_global")
unsigned short wavrWordCounter;

#pragma DATA_SECTION( wavrChNum, 		".wavr_global")
unsigned short wavrChNum;

#pragma DATA_SECTION(fsram_frameQ, 		".wavr_global")
#pragma DATA_SECTION(fsram_wrptr, 		".wavr_global")
#pragma DATA_SECTION(fsram_rdptr, 		".wavr_global")
#pragma DATA_SECTION(fsram_frameNum, 	".wavr_global")
#pragma DATA_SECTION(fsram_noiseFrameNum,".wavr_global")
// Following to implement an SRAM queue.
int *	fsram_frameQ;
unsigned short	fsram_wrptr;
unsigned short	fsram_rdptr;
unsigned short	fsram_frameNum;
unsigned short	fsram_noiseFrameNum;

extern EncoderInputBitstream 	eib;
extern EncoderOutputBitstream 	eob;

/*-- FUNCTIONS ---------------------------------------------------------------*/
#pragma CODE_SECTION(ENCODER__wav, ".wavr_code")
///
/// Function serves as the WAV encoder task handle.
///
/// @return 
///		Always return TRUE.
///
BOOL ENCODER__wav(void)
{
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
			if(fsram_frameNum != MAX_FSRAM_QFRAME)
			{
				// Check to rewind. 
				if(fsram_rdptr == ENCODER_FSRAM_BUFLEN) fsram_rdptr = 0;
				
				// Write to frame.
				memcpy((USHORT *)mediaPipe->WrFrame.Frame,
						fsram_frameQ + fsram_rdptr,
						ENCODER_MEDIA_PIPE_FRAMELEN );

				fsram_rdptr += ENCODER_MEDIA_PIPE_FRAMELEN;				
				fsram_frameNum++;
				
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
			if(0==SEM_count(SEM_media)) SEM_post(SEM_media);	
		}		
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
				PIPE_readNext(&Encoder.pipe);
				return TRUE;
			}
		
			wavrFrameIdx++;
			tmpUL = wavrFrameIdx*576/44100;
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
				fsram_frameNum += fsram_noiseFrameNum;
				fsram_rdptr += fsram_noiseFrameNum*ENCODER_MEDIA_PIPE_FRAMELEN;
				if(fsram_frameNum > MAX_FSRAM_QFRAME) 
				{
					fsram_frameNum = MAX_FSRAM_QFRAME;
					fsram_rdptr    = fsram_wrptr;
				}			
			}
		}

		// Setup sample rate conversion output buffer.
 		ASRC_setInput(&LeftSRC, (int *)pipe->RdFrame.Frame);				
		ASRC_setInput(&RightSRC, (int *)pipe->RdFrame.Frame + ENCODER_PIPE_FRAMELEN/2 );       
		
		/* loop over sample rate converter until input buffers are empty */
		while (ASRC_isInputBufferEmpty(&LeftSRC) == 0) 
		{	
			// run the left and right channels
			ASRC_apply(&LeftSRC);						
			ASRC_apply(&RightSRC);
		
			if (ASRC_isOutputBufferFull(&LeftSRC)) 
			{
				ASRC_setOutput(&LeftSRC, SRC_buf);
				ASRC_setOutput(&RightSRC, SRC_buf + WAV_SRC_BUFLEN/2);	
				
				/* Is queue writable? */
				if( fsram_frameNum > wavrChNum )
				{
					int len;
					
					// Check to rewind.
					if(fsram_wrptr == ENCODER_FSRAM_BUFLEN) fsram_wrptr = 0;
					
					len = (1==wavrChNum)? WAV_SRC_BUFLEN/2:WAV_SRC_BUFLEN;
					ENCODER__wavEncode(	SRC_buf, 
										fsram_frameQ + fsram_wrptr, 
										len, wavrChNum);
					
					fsram_wrptr += len;				
					fsram_frameNum -= wavrChNum;		
				}		
				else 			
				{
					// No frame left, simply return.
					// Post media task to prevent dead lock. 
					if(0==SEM_count(SEM_media)) SEM_post(SEM_media);
				}				
			}
		}
		PIPE_readNext(&Encoder.pipe);
	}

		
	// Is there any free media frame?
	while( PIPE_writeFrameNum(mediaPipe) )
	{
		// Check queue to read.
		if(fsram_frameNum < MAX_FSRAM_QFRAME - RESERVED_SRAM_QFRAME)
		{
			// Check to rewind. 
			if(fsram_rdptr == ENCODER_FSRAM_BUFLEN) fsram_rdptr = 0;
				
			// Write to frame.
			memcpy((USHORT *)mediaPipe->WrFrame.Frame,
					fsram_frameQ + fsram_rdptr,					
					ENCODER_MEDIA_PIPE_FRAMELEN );

			fsram_rdptr += ENCODER_MEDIA_PIPE_FRAMELEN;				
			fsram_frameNum++;
				
			// validate frame.
			PIPE_writeNext(mediaPipe);
			if(0==SEM_count(SEM_media)) SEM_post(SEM_media);
		}
		else 
		{
			Coder.flag &= ~F_CODER_ENCODER_DATAPENDING;
			return TRUE;
		}
	}		
	Coder.flag |= F_CODER_ENCODER_DATAPENDING;
	return TRUE;
}


#pragma CODE_SECTION(ENCODER__createWaveHeader, ".sram3_resident")
///
/// Function create wave file header and get parameters from RecordQualty.
/// 
/// @param hdr
///			header pointer.
///
/// @return
///			zero if header successfully created, otherwise -1.
int ENCODER__createWaveHeader( USHORT * hdr )
{	
	ES_SOURCE es = ENCODER_getSource();
	
	hdr[0] = 0x5249;	//"RI"
	hdr[1] = 0x4646;	//"FF"
	
	hdr[2] = hdr[3] = 0;//ChunkSize, will be written before file closed.
	
	hdr[4] = 0x5741;	//"WA"
	hdr[5] = 0x5645;	//"VE"
	
	hdr[6] = 0x666d;	//"fm"
	hdr[7] = 0x7420;	//"t "
	
	hdr[8] = 0x1000;	//Subchunk1Size = 16
	hdr[9] = 0;
	
	hdr[10] = 0x0100;	//AudioFormat = 1 (PCM)
	
	// Mono mode only in Microphone record. 
	if( (ES_MIC == es)||((!SYS_isHDDpresent())&&(WAV_RECQUALITY_INDEX+2 == sysParam.recQuality)) )
	{
		hdr[11] = 0x0100;	//NumChannels =1
		hdr[16] = 0x0200;	//BlockAlign
	}
	else
	{
		hdr[11] = 0x0200;	//NumChannels =2	
		hdr[16] = 0x0400;	//BlockAlign
	}
			
	// Get sample rate value from RecordQuality 
	switch(sysParam.recQuality)
	{
		case WAV_RECQUALITY_INDEX:					
			hdr[12] = 0x401F;	//SampleRate = 8000, 
			hdr[13] = 0;
			
			if(ES_MIC == es)
			{
				hdr[14] = 0x803E;	//ByteRate
				hdr[15] = 0x0000;
			}
			else
			{
				hdr[14] = 0x007D;	//ByteRate
				hdr[15] = 0x0000;
			}				
			break;
			
		case WAV_RECQUALITY_INDEX + 1:		
			hdr[12] = 0x44AC;	//SampleRate = 44100, 
			hdr[13] = 0;
			
			if(ES_MIC == es)
			{
				hdr[14] = 0x8858;	//ByteRate
				hdr[15] = 0x0100;				
			}
			else
			{
				hdr[14] = 0x10B1;	//ByteRate
				hdr[15] = 0x0200;	
			}				
			break;
			
		case WAV_RECQUALITY_INDEX + 2:
		
			hdr[12] = 0x80BB;	//SampleRate = 48000, 
			hdr[13] = 0;
			
			// Due file system overhead, we are not able to support 48KHz WAV 
			// stereo recording into NAND flash.
			if( (ES_MIC == es)||(!SYS_isHDDpresent()) )
			{
				hdr[14] = 0x0077;	//ByteRate
				hdr[15] = 0x0100;	
			}	
			else
			{
				hdr[14] = 0x00EE;	//ByteRate
				hdr[15] = 0x0200;	
			}			
			break;
			
		default:
			break;
	}
	
	hdr[17] = 0x1000;	//BitsPerSample
	
	/* add 4 more bytes into hdr. */
	hdr[18] = 0x6461;	//"da"
	hdr[19] = 0x7461;	//"ta"
	
	hdr[20] = hdr[21] = 0;	//Subchunk2Size, will be written before file closed.


	// Assume an arbitrary big size to support revive crashed recording.
	{
		unsigned long 	size = 0x03fffffff;

		// Write file size into wav header (ChunkSize) counted by bytes. 
		hdr[2] = ((size * 2) - 8) & 0x0FFFF;
		hdr[2] = (hdr[2] << 8) | ((hdr[2] >> 8) & 0x0FF);
				
		hdr[3] = (((size * 2) - 8) >> 16) & 0x0FFFF;
		hdr[3] = (hdr[3] << 8) | ((hdr[3] >> 8) & 0x0FF);
				
		// Write data chunk size into wav header (data SubchunkSize). 
		hdr[20] = ((size * 2) - 44)  & 0x0FFFF;
		hdr[20] = (hdr[20] << 8) | ((hdr[20] >> 8) & 0x0FF);
				
		hdr[21] = (((size * 2) - 44) >> 16) & 0x0FFFF;
		hdr[21] = (hdr[21] << 8) | ((hdr[21] >> 8) & 0x0FF);
	}
	
	return 0;
}


#pragma CODE_SECTION(ENCODER__wavEncode, ".wavr_code")
///
/// Function serves as the WAV encoder task handle. Convert big-endian audio data
/// into little-endian.
///
/// @param in
///			Input data buffer.
/// @param out
///			Output data buffer.
/// @param len
///			data length in words.
/// @param chNum
///			number of channels.
/// @return
///		output data length in words.
int ENCODER__wavEncode( int * in, int * out, int len, int chNum )
{
	int *		in2 = in+len/2;
	int			dlen= len;

	if(1 == chNum) 
	{
		while(len--)
		{
			*out++ = ( (*in) << 8 ) | ( ((*in) >> 8) & 0x00ff);
			in++;															
		}						
	}
	else
	{
		len /= 2;
		while(len--)
		{
			*out++ = ( (*in) << 8 ) | ( ((*in) >> 8) & 0x00ff);
			*out++ = ( (*in2) << 8 ) | ( ((*in2) >> 8) & 0x00ff);
			in++;	
			in2++;										
		}					
	}		
		
	return dlen;		
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
