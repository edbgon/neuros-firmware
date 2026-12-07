/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to set up WAV decoder data input.
///
/// <B>REVISION</B>
/// @li 12/01/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_assert.h"
#include "../codec/codec.h"
#include "../coder/coder.h"
#include "decoder.h"

#ifdef WAV_SUPPORT
/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
BOOL DECODER__wavReadHeader(st_DECODER *);

#define wavRETURN(n, ret) {BITSTRM_remove(pDecoder->decodeBitstrm, n); return ret; }

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
extern st_WAVHEADER 	wvHeader;
extern unsigned long	wvEndOfReadPtr;
extern unsigned long	wvFastFwdLen;
extern unsigned long 	wvAverageWordRate;

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DECODER__wavfirst, ".wav_code")
///
/// Function check to set up WAV decoder input bit stream.
///
/// @return
///			TRUE if valid WAV header is found, otherwise FALSE.
///
BOOL DECODER__wavfirst( void )
{
	USHORT    strmLen;
	//USHORT *  pDst;
	
	// Check WAV header. */
	BITSTRM_pack(Decoder.decodeBitstrm);
	strmLen = BITSTRM_numDataWords(Decoder.decodeBitstrm); 
	if(strmLen > sizeof(st_WAVHEADER))
	{
		if( TRUE == DECODER__wavReadHeader(&Decoder) ) 
		{
			PCM_samplerateChanged();
			Pcm.sampleRate = Decoder.status.sampleRate;
			// Reset bookmark.
			if(Audio.offset) 
			{
				Decoder.flag |= DEC_FFWD|DEC_MEDIASEEK;
				DECODER__wav();
			}
			BITSTRM_pack(Decoder.decodeBitstrm); 
			return TRUE;
		}
	}	
	// Return FALSE if header is invalid, coder will keep calling this routine
	// until valid header is found or media has been gone through completely.
	return FALSE;
}


#pragma CODE_SECTION(DECODER__wavReadHeader, ".wav_code")
///
/// Function read wave file header and parse parameters into decoder.status.
///
/// @param pDecoder
///			Decoder control pointer.
/// @return
///			TRUE if valid header found, otherwise FALSE.
///
BOOL DECODER__wavReadHeader( st_DECODER * pDecoder )
{	
	char 			info[4];
	unsigned long 	tempSize;
	unsigned int *	pD;
	unsigned int *	pStart;
	int				numWords;
	
	numWords = BITSTRM_numDataWords(pDecoder->decodeBitstrm);
	pD     = 
	pStart = (unsigned int *)BITSTRM_readPtr(pDecoder->decodeBitstrm);	
	
	/* Parameter Transform: little-endian to big-endian */
	wvHeader.chID[0] = pD[0] >> 8;
	wvHeader.chID[1] = pD[0] & 0x0FF;
	wvHeader.chID[2] = pD[1] >> 8;
	wvHeader.chID[3] = pD[1] & 0x0FF;
	
	wvHeader.ckSize = (pD[3] << 8) | ((pD[3] >> 8) & 0x0FF);	
	wvHeader.ckSize = (wvHeader.ckSize<<16) | (pD[2] << 8) | ((pD[2] >> 8) & 0x0FF);
	
	wvHeader.wave_ckID[0] = pD[4] >> 8;
	wvHeader.wave_ckID[1] = pD[4] & 0x0FF;
	wvHeader.wave_ckID[2] = pD[5] >> 8;
	wvHeader.wave_ckID[3] = pD[5] & 0x0FF;
	
	wvHeader.fmt_ckID[0] = pD[6] >> 8;
	wvHeader.fmt_ckID[1] = pD[6] & 0x0FF;
	wvHeader.fmt_ckID[2] = pD[7] >> 8;
	wvHeader.fmt_ckID[3] = pD[7] & 0x0FF;
	
	wvHeader.fmt_ckSize = (pD[9] << 8) | ((pD[9] >> 8) & 0x0FF);
	wvHeader.fmt_ckSize = (wvHeader.fmt_ckSize<<16) | (pD[8] << 8) | ((pD[8] >> 8) & 0x0FF);
	
	wvHeader.formatTag = (pD[10] << 8) | ((pD[10] >> 8) & 0x0FF);
	wvHeader.nChannels = (pD[11] << 8) | ((pD[11] >> 8) & 0x0FF);
	wvHeader.nSamplesPerSec = (pD[13] << 8) | ((pD[13] >> 8) & 0x0FF);
	wvHeader.nSamplesPerSec = (wvHeader.nSamplesPerSec<<16) | (pD[12] << 8) | ((pD[12] >> 8) & 0x0FF);
		
	wvHeader.nAvgBytesPerSec = (pD[15] << 8) | ((pD[15] >> 8) & 0x0FF);	
	wvHeader.nAvgBytesPerSec = (wvHeader.nAvgBytesPerSec<<16) | (pD[14] << 8) | ((pD[14] >> 8) & 0x0FF);
	
	wvHeader.nBlockAlign = (pD[16] << 8) | ((pD[16] >> 8) & 0x0FF);	
	wvHeader.nBitsPerSample = (pD[17] << 8) | ((pD[17] >> 8) & 0x0FF);
	
	/* Check if is a right wav file */
    if( (strncmp(wvHeader.chID,"RIFF",4) != 0)||
    	(strncmp(wvHeader.wave_ckID,"WAVE",4) != 0)||
    	(strncmp(wvHeader.fmt_ckID,"fmt ",4) != 0)||
    	(wvHeader.formatTag != 1))
	{	//return wrong_format;
		wavRETURN(numWords, FALSE);
	}

    // Assuming bitstream is BIG enough to hold the entire WAV header section.
    
    /* Skip rest of fmt header */
	//FAT_fseek(wavefile, ((wvHeader.fmt_ckSize-16)/2), SEEK_MID);
	pD += (sizeof(st_WAVHEADER)-6 + ((wvHeader.fmt_ckSize-16)/2));
	
	/* There may be additional subchunks in Wave. */
	// bobris: skip any chunk before "data" ("LIST"/INFO, "id3 ", "fact",
	// ...); 2.23 accepted only "fact" and skipped every WAV with a tag
	// chunk, which most tools write before the audio. A chunk that does not
	// fit in the input buffer (e.g. a tag with cover art) still rejects the
	// file, but without the assertion.
	while (1)
    {
		if(pD + 4 > pStart + numWords)
		{
			wavRETURN(numWords, FALSE);
		}
		info[0] = pD[0] >> 8;
		info[1] = pD[0] & 0x0FF;
		info[2] = pD[1] >> 8;
		info[3] = pD[1] & 0x0FF;
		
		if (strncmp(info,"data",4) == 0)
		{
			/* It's "data" subchunk. Skip following 4 bytes. */
			pD += 4;
			BITSTRM_remove(pDecoder->decodeBitstrm, pD-pStart);
			break;
		}
		else
		{
			/* Some other type of chunk -- skip it (sizes are padded to even) */
			tempSize = (pD[3] << 8) | ((pD[3] >> 8) & 0x0FF);
			tempSize = (tempSize<<16) | (pD[2] << 8) | ((pD[2] >> 8) & 0x0FF);
			tempSize = (tempSize + 1) >> 1;
			if( tempSize >= (unsigned long)(pStart + numWords - pD) )
			{
				wavRETURN(numWords, FALSE);
			}
			pD += 4 + (unsigned int)tempSize;
		}
    }

	/* Pass parameters to Decoder. */
	Decoder.status.numChannels = wvHeader.nChannels; 
	Decoder.status.sampleRate = wvHeader.nSamplesPerSec;
	Decoder.status.bitRate = wvHeader.nAvgBytesPerSec * 8;
	Decoder.status.isValid = TRUE;	
	
	// Initialize status frameSize, which will then be used
 	// in DECODER__wav to determine if enough data is
	// available in input bitstream.
	Decoder.status.frameSize = WAV_PIPE_FRAMELEN*16/wvHeader.nBitsPerSample;
	wvFastFwdLen      = 5L*Decoder.status.bitRate>>4;
	wvAverageWordRate = wvHeader.nAvgBytesPerSec/2;
	
	/*
	if(1 == wvHeader.nChannels)	
	{
		//Decoder.status.fastFwdLen >>= 1;
		wvFastFwdLen >>= 1;
		wvAverageWordRate >>= 1;
	}
	*/
	Decoder.firstPacketOffset = pD-pStart;
	
	return TRUE;
}
#endif

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
