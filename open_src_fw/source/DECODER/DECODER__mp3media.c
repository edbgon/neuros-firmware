/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides mp3 decoder media data access handle.
///
/// <B>REVISION</B>
/// @li 11/05/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../codec/codec.h"
#include "../audio/audio.h"
#include "decoder.h"
#include "gapless.h"				// bobris: gapless MP3
#include "../message/message.h"


/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
// bobris gapless MP3 (see gapless.h; decode side in DECODER__mp3.c).
unsigned long  mp3FileEnd;		// effective end of the current file (words, ID3v1 cut)
unsigned long  mp3GapOldEnd;	// where the decoder leaves the old file (words)
unsigned long  mp3GapNewStart;	// the new file's first frame (words, after ID3v2)
unsigned short mp3GapDrop;		// frames to drop after the join (delay, Xing)

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(_mp3GapSwitch, ".mp3_code")
// bobris gapless: the current file has been read up to its effective end and
// the next track is armed. Continue with the next file after its ID3v2 tag;
// the decoder joins when it reaches mp3GapOldEnd.
static void _mp3GapSwitch(void)
{
	USHORT			hdr[32];		// media task stack is 768 words
	ULONG			start = 0;
	USHORT			n, i;
	USHORT			xing = 0;

	TSK_disable();
	mp3GapOldEnd  = mp3FileEnd;
	Audio.file    = Gapless.file;
	Audio.offset  = 0;
	Gapless.state = GAP_SWITCHED;
	TSK_enable();
	DECODER_cacheDepthReset(1);	// the playback cache looks the new file up
	mp3FileEnd = Audio.file.size;

	// ID3v2: "ID3", version, flags, 4-byte syncsafe size (+10 with a footer).
	n = DECODER_getData((int *)hdr, 0, 5);
	if( (5 == n) && (hdr[0] == 0x4944) && ((hdr[1] >> 8) == '3') )
	{
		ULONG size = ((ULONG)((hdr[3] >> 8) & 0x7F) << 21) | ((ULONG)(hdr[3] & 0x7F) << 14) |
					 ((ULONG)((hdr[4] >> 8) & 0x7F) << 7)  |  (ULONG)(hdr[4] & 0x7F);
		size += 10;
		if(hdr[2] & 0x0010) size += 10;
		start = size >> 1;
	}

	// A Xing/Info (LAME) frame decodes to silence: drop it too.
	n = DECODER_getData((int *)hdr, start, 32);	// Xing/Info is <= 36 bytes into the frame
	for(i = 0; (i + 2) < n; i++)
	{
		if( ((hdr[i] == 0x5869) && (hdr[i+1] == 0x6E67)) ||		// "Xing"
			((hdr[i] == 0x496E) && (hdr[i+1] == 0x666F)) ||		// "Info"
			(((hdr[i] & 0xFF) == 'X') && (hdr[i+1] == 0x696E) && ((hdr[i+2] >> 8) == 'g')) ||
			(((hdr[i] & 0xFF) == 'I') && (hdr[i+1] == 0x6E66) && ((hdr[i+2] >> 8) == 'o')) )
		{
			xing = 1;
			break;
		}
	}

	mp3GapNewStart  = start;
	mp3EndOfReadPtr = start;
	mp3GapDrop      = xing ? 2 : 1;	// + one frame for the encoder delay
}

#pragma CODE_SECTION(DECODER__mp3media, ".mp3_code")
///
/// Function serves as the decoder media access task handle. 
///
/// @return
/// 		Data length in words that are added into bitstream.
///
USHORT DECODER__mp3media(void)
{
	USHORT * 		pDst;
	USHORT	 		strmLen;
	USHORT	 		dataLen = 0;
	
	BITSTRM_pack(Decoder.inputBitstrm);
	strmLen = BITSTRM_numWordsFree(Decoder.inputBitstrm); 
	
	if( (strmLen > READ_THRESHOLD) )
	{
		Audio.fptr = mp3EndOfReadPtr;
		if(0 == Audio.fptr) mp3FileEnd = Audio.file.size;	// bobris

		// bobris gapless: ask for the next track near the end; at the
		// effective end switch to it, or end the track.
		if( (GAP_IDLE == Gapless.state) && (mp3FileEnd > Audio.fptr) &&
			(mp3FileEnd - Audio.fptr < GAP_REQUEST_WORDS) )
		{
			Gapless.state = GAP_REQUESTED;
			mMSG_send(uiParentMsgQ, SYS_MSG_ID, SGAPLESSNEXT, DONTCARE, 0);
		}
		if(Audio.fptr >= mp3FileEnd)
		{
			if(GAP_ARMED == Gapless.state)
			{
				_mp3GapSwitch();
				Audio.fptr = mp3EndOfReadPtr;
			}
			else
			{
				DECODER_stop();		// end of the track (ID3v1 tag not read)
				return 0;
			}
		}

		pDst = (unsigned short *)BITSTRM_writePtr(Decoder.inputBitstrm);
		dataLen = DECODER_getData((int*)pDst, Audio.fptr, strmLen);

		// bobris: never feed a trailing ID3v1 tag ("TAG", last 128 bytes)
		// to the decoder; it can decode to a noise burst.
		{
			ULONG t = Audio.file.size - 64;
			if( (Audio.file.size > 64) && (Audio.fptr <= t) && (t + 1 < Audio.fptr + dataLen) &&
				(pDst[t - Audio.fptr] == 0x5441) && ((pDst[t - Audio.fptr + 1] >> 8) == 'G') )
			{
				mp3FileEnd = t;
				dataLen = (USHORT)(t - Audio.fptr);
			}
		}
		Audio.fptr += dataLen;
		mp3EndOfReadPtr = Audio.fptr;
		/* Add to decoder bitstream object. */
		BITSTRM_add(Decoder.inputBitstrm, dataLen);  
	}	
	return dataLen;	
}

	
/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
