/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides WAV decoder handle.
///
/// <B>REVISION</B>
/// @li 12/01/2003 M.GAO	<br>
///     Initial creation.
/// @li 03/31/2004 M.GAO	<br>
///		Globally check media seek flag to support A/B mode.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../message/message.h"
#include "../codec/codec.h"
#include "../coder/coder.h"
#include "decoder.h"

#ifdef WAV_SUPPORT
/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
st_WAVHEADER 	wvHeader;
unsigned long	wvReadPtr;
unsigned long	wvEndOfReadPtr;
unsigned long	wvFastFwdLen;
unsigned long 	wvAverageWordRate;
unsigned short	wvSilence;

#pragma DATA_SECTION(wavBitstreamData, "wav_bitstream_data")
Uns wavBitstreamData[WAV_INPUT_BUFFER_SIZE];

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DECODER__wav, ".wav_code")
///
/// Function serves as the wav decoder task handle.
///
/// @return 
///			FALSE if more data is needed, otherwise TRUE;
///
BOOL DECODER__wav(void)
{
	unsigned long	tmpUL;
	PIPE_Obj * 		pipe = &Decoder.pipe;
	int				error = DECODE_NO_ERROR;
	int				dataLength;
	BOOL			ret = TRUE;
	
	// Try to decode as long as output pipe is open.
   	while( PIPE_writeFrameNum(pipe) ) 
   	{	
		BITSTRM_pack(Decoder.decodeBitstrm); 
		dataLength = BITSTRM_numDataWords(Decoder.decodeBitstrm);            	
  	
		// YES. valid data detected, prepare to decode.			
		if ( Decoder.flag & (DEC_FFWD|DEC_FRWD|DEC_MEDIASEEK) )
		{
			BITSTRM_remove(Decoder.decodeBitstrm, dataLength);			
			if(Decoder.flag & DEC_MEDIASEEK) 
			{
				wvEndOfReadPtr = Audio.offset;
				Decoder.flag &= ~DEC_MEDIASEEK;
			}
			else
			{
				if(Decoder.flag & DEC_FFWD) wvEndOfReadPtr += wvFastFwdLen;
				else if(wvEndOfReadPtr>wvFastFwdLen+Decoder.firstPacketOffset)
					wvEndOfReadPtr -= wvFastFwdLen;
				else
				{	
					// Send silence to get rid of the noise.
					wvSilence = 6L*Decoder.status.bitRate/8000L;
					wvEndOfReadPtr = Decoder.firstPacketOffset;				
				}
			}			
			wvReadPtr = wvEndOfReadPtr;			
			Decoder.flag &= ~(DEC_FFWD|DEC_FRWD);
			ret = FALSE;
			break;
		}
		else
		{		
			if(wvSilence)
			{
				GEN_zeroOut((UINT16*)pipe->WrFrame.Frame, WAV_PIPE_FRAMELEN);
				wvSilence--;
			}
			else
			{
				// is there enough data to be decoded?
			  	if( dataLength < WAV_INPUT_BUFFER_SIZE - READ_THRESHOLD_WAV ) ret = FALSE;
			   	
			   	if( dataLength < (Decoder.status.frameSize) )
			   	{    
			      	// NO. data not enough yet, bring up media task. 
			      	return ret;   	  	
			   	}
			   	
				// decode the bitstream 
				error = DECODER__wavdecode(Decoder.decodeBitstrm, (Int *)pipe->WrFrame.Frame);
			}
			
			// no error, output the data, prepare for the next write as well. 
			if (error == DECODE_NO_ERROR) PIPE_writeNext(pipe);
		}
	}	
	
	BITSTRM_pack(Decoder.decodeBitstrm); 
	// Check to update time.
	tmpUL = 0;
	if(wvReadPtr > Decoder.firstPacketOffset)       
		tmpUL = (wvReadPtr-Decoder.firstPacketOffset)/wvAverageWordRate;
	if ( Audio.playtime != tmpUL )
	{
   		Audio.playtime = tmpUL;
   		mMSG_send(sysMsgQ, SYS_MSG_ID, SAUDIOTIME_UPDT, DONTCARE, 0);
   	} 		
	
	return ret;	
}   

#pragma CODE_SECTION(DECODER__wavdecode, ".wav_code")
///
/// Function serves as the WAV decoder to convert little-endian audio data 
/// into big-endian.
///
/// @param in
///			Decoder input bitstream.
/// @param out
///			Decoder output data.
/// @return
///			Error code.
///
int DECODER__wavdecode(BITSTRM_Obj *in, int * out)
{
	int *pSrc, *pDst, *pDst1;
	int nBitsPerSample;
	int len;
		
	pSrc = (int*)BITSTRM_readPtr(in);
	pDst = out;
	pDst1 = pDst + (WAV_PIPE_FRAMELEN/2);
					
	//nBitsPerSample = Decoder.status.bitRate/(Decoder.status.numChannels*Decoder.status.sampleRate);
	nBitsPerSample = wvHeader.nBitsPerSample;
		
	switch(Decoder.status.numChannels)
	{
		case 1:	//Mono
			switch(nBitsPerSample)
			{
				case 8:
					len = WAV_PIPE_FRAMELEN/4;
					while(len--)
					{
						//	*pDst = (((*pSrc) & 0x0FF00) - 128) >> 1; 
						// Subtracting 8-bit unsigned data from 128 increases noise.								
						*pDst1 = 
						*pDst = (((*pSrc) & 0x0FF00)) >> 1;
								
						//	*pDst = ~(*pDst) + 1;	
						// 	Converting to 2's complement increases noise.
						pDst++;
						pDst1++;
								
						//	*pDst = (((*pSrc) & 0x0FF) - 128) << 7;
						*pDst1 = 
						*pDst = (((*pSrc) & 0x0FF) ) << 7;
						//	*pDst = ~(*pDst) + 1;								
						pDst++;
						pDst1++;
						pSrc++;							
					}
					//  Advances the read pointer.
					BITSTRM_remove(in, WAV_PIPE_FRAMELEN/4);
					wvReadPtr += WAV_PIPE_FRAMELEN/4;
					break;
					
				case 16:
					len = WAV_PIPE_FRAMELEN/2;
					while(len--)
					{						
						//*(pDst+(WAV_PIPE_FRAMELEN/2)) = (((*pSrc) & 0x0FF) << 8) | (((*pSrc) & 0x0FF00) >> 8);
						*pDst1 = 
						*pDst = ((*pSrc) << 8) | (((*pSrc) >> 8) & 0x0FF);
																
						pDst++;
						pDst1++;						
						pSrc++;		
					}
					//  Advances the read pointer.
					BITSTRM_remove(in, WAV_PIPE_FRAMELEN/2);
					wvReadPtr += WAV_PIPE_FRAMELEN/2;
					break;
						
				default:
					break;
			}				
			break;
				
		case 2:	//Stereo
			switch(nBitsPerSample)
			{
				case 8:
					len = WAV_PIPE_FRAMELEN;
					while(len--)
					{
						if( len & 0x01 )	
						{	
							// Lower half Decoder.pipe.WrFrame.Frame stored left channel 
							// samples (even address in Decoder.decodeBitstrm).
							//*pDst = (((*pSrc) & 0x0FF00) >> 8) << 7;
							*pDst = ((*pSrc) & 0x0FF00) >> 1 ;
							//	*pDst = ~(*pDst) + 1;
						}	
						else		
						{
							// Upper half Decoder.pipe.WrFrame.Frame stored right channel 
							// samples (odd address in Decoder.decodeBitstrm).
							*pDst1 = ((*pSrc) & 0x0FF) << 7;
							//	*(pDst+(WAV_PIPE_FRAMELEN/2)) = ~(*(pDst+(WAV_PIPE_FRAMELEN/2))) + 1;
							pDst++;
							pDst1++;						
							pSrc++;									
						}
					}
					//  Advances the read pointer.
					BITSTRM_remove(in, WAV_PIPE_FRAMELEN/2);
					wvReadPtr += WAV_PIPE_FRAMELEN/2;
					break;
					
				case 16:
					// Stereo 16-bit Mode.
					// Read number of WAV_PIPE_FRAMELEN samples from decodeBitstrm.
					// Change data format from little-endian to big-endian.
					len = WAV_PIPE_FRAMELEN;
					while(len--)
					{
						if( len & 0x01 )	
						{	
							// Low-address half Decoder.pipe.WrFrame.Frame stored left channel 
							// samples (even address in Decoder.decodeBitstrm).
							 *pDst = ((*pSrc) << 8) | (((*pSrc) >> 8) & 0x0FF);
							 pDst++;	
						}	
						else		
						{
							// High-address half Decoder.pipe.WrFrame.Frame stored right channel 
							// samples (odd address in Decoder.decodeBitstrm).
							*pDst1 = ((*pSrc) << 8) | (((*pSrc) >> 8) & 0x0FF);
							pDst1++;						
						}
						pSrc++;										
					}
						
					//  Advances the read pointer.
					BITSTRM_remove(in, WAV_PIPE_FRAMELEN);
					wvReadPtr += WAV_PIPE_FRAMELEN;
					break;
					
				default:
					break;
			}
			break;
				
		default:
			break;
	}
	return DECODE_NO_ERROR;
}
     
#endif

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
