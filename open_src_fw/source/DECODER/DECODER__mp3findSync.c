/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to find frame sync in MP3 data stream.
///
/// <B>REVISION</B>
/// @li 11/05/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../codec/codec.h"
#include "decoder.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static BOOL _isMp3Header(short * pD, short * pOffset);

#define MPEG_SYNCMASK	0xFFE0

#define MPEG_VMASK		0x0018
#define MPEG_VSHIFT		3
#define MPEG_V1		0x0018
#define MPEG_V2		0x0010
#define MPEG_V25	0x0000
#define MPEG_V_RSV	0x0008

#define MPEG_LMASK		0x0006
#define MPEG_LSHIFT		1
#define MPEG_L1		0x0006
#define MPEG_L2		0x0004
#define MPEG_L3		0x0002
#define MPEG_L_RSV	0x0000

#define MPEG_CRCMASK	0x0001

#define MPEG_BRMASK		0x0F
#define MPEG_BRSHIFT	12

#define MPEG_SRMASK		0x03
#define MPEG_SRSHIFT	10

#define MPEG_PADMASK	0x0200

#define MPEG_CHMASK		0x00C0

#define MPEG_EMPMASK	0x0003

/*-- STATIC DATA ------------------------------------------------------------*/
static short V;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DECODER__mp3findSync, ".mp3_code")
// Function finds number of frame sync in the specified input stream and
// advances the data stream pointer.
short DECODER__mp3findSync(st_DECODER * pDecoder, short numOfSync )
{
   short		isOddByte = 0;
   short		syncNum = 0;
   short		actualSeekNum;
   short		startByte = 0;
   short		headerFound = 0;
   short		offset;
   short		addOne = 0;
   int *		pPrevDataPtr;
   int *		pD;
   int * 		pStart;
   int *		pEnd;
   short		header[2];
	   
	/*
	 * Read back start and end pointer of data buffer.
	 */
	pD =
	pStart = (int *)BITSTRM_readPtr(pDecoder->decodeBitstrm);

	pEnd = pStart + BITSTRM_numDataWords(pDecoder->decodeBitstrm);
   
	while(1)
	{
		if( isOddByte )
		{
			header[0] = ((unsigned short)( (*pD) << 8) ) | 
						((((unsigned short)(*(pD+1)))>>8) & 0x00FF);
														
			header[1] = ((unsigned short)( (*(pD+1)) << 8) ) | 
						((((unsigned short)(*(pD+2)))>>8) & 0x00FF);
		}
			
		else
		{
			header[0] = (unsigned short)(*pD);

			header[1] = (unsigned short)(*(pD+1));
		}
			
		if( _isMp3Header( header, &offset ) == TRUE)
		{
			if(headerFound == 0)
			{
				headerFound++;
			}
			
			else if(headerFound == 1)
			{					
				headerFound++;
					
				/*
				 * First header found, we'll check to return.
				 */
				if( 0 == numOfSync )
				{						
					
					BITSTRM_remove(pDecoder->decodeBitstrm, startByte/2);
						
					return 0;					
				}
					
				/*
 				 * If it is not MPEG version 1, each frame takes 576 samples.
 				 */
				//actualSeekNum = ( V != MPEG_V1 )? numOfSync << 1 : numOfSync;
				actualSeekNum = ( V != 3 )? numOfSync << 1 : numOfSync;
			}
			
			if( headerFound == 2)
			{
				syncNum++;
					
				if( syncNum >= actualSeekNum) break;
			}		
			
			
			// Record current data pointer.
			pPrevDataPtr = pD;
			
			/*
			 * Points to next header.
			 */				 
			pD+= (offset + isOddByte)/2;

			isOddByte = (offset + isOddByte)&0x01;		
		}
		
		else
		{
			/*
			 * This is not a header, restart from the beginning.
			 */
			startByte++;

			syncNum	= 0;
			
			headerFound = 0;
			
			pD = pStart + (startByte/2);
			
			isOddByte = startByte & 0x01;	

			/*
			 * If the frame sync does not exist in the first word, we'll
			 * potentially lose one frame due to the MP3 decoder operation,
			 * let's add one here.
			 */
			if(startByte > 1) addOne = 2;				
		}
			
		if(pD >= (pEnd- 80) ) 
		{
			if(headerFound < 2)
			{
				/*
				 * No header found, return -1.
				 */
				BITSTRM_remove(pDecoder->decodeBitstrm, startByte/2);
	
				return -1;
			}
			else
			{
				 pD = pPrevDataPtr;
				
				 break;
			}
		}
	} 
	
	BITSTRM_remove(pDecoder->decodeBitstrm, pD-pStart);

	/*
	 * If it is not MPEG version 1, each frame takes 576 samples.
	 */
	//return ( V != MPEG_V1 )? syncNum/2 : syncNum; 
	return ( V != 3 )? (syncNum + addOne)/2 : syncNum + addOne; 		
}

/*----------------------------------------------------------------------------*/
/* Defined to be globals to speed up */
short		brV1L1[16] 	= {0,32,64,96,128,160,192,224,
							256,288,320,352,384,416,448,0};
short		brV1L2[16]	= {0,32,48,56,64,80,96,112,
							128,160,192,224,256,320,384,0};
short		brV1L3[16] 	= {0,32,40,48,56,64,80,96, 
							112,128,160,192,224,256, 320, 0};
short		brV2L1[16] 	= {0,32,48,56,64,80,96,112,
							128,144,160,176,192,224,256,0};
short		brV2L23[16] = {0,8,16,24,32,40,48,56,
							64,80,96,112,128,144,160,0 };

short * 	brVL[4][3] 	= { {brV2L23,brV2L23,brV2L1},	// V2.5
							{NULL, NULL, NULL},			// reserved.
							{brV2L23,brV2L23,brV2L1},	// V2.0
							{brV1L3,brV1L2,brV1L1} };	// V1.0
																																
long		srV1[4]		= {44100,48000,32000, 0};
long		srV2[4] 	= {22050,24000,16000, 0};
long		srV25[4]	= {11025,12000, 8000, 0};

long *		srV[4] 		= { srV25, NULL, srV2, srV1 };

#pragma CODE_SECTION(_isMp3Header, ".mp3_code")
static BOOL _isMp3Header(short * pD, short * pOffset){
	
	short	L;
	short padding;
	short BR;
	long	multiplier;
	long 	SR;
	long	tmp;
			
	if( ((*pD) & MPEG_SYNCMASK) == MPEG_SYNCMASK )
	{			
		/* Potential sync found. */
		
		/* MPEG version. */
		V = (*pD) & MPEG_VMASK;
		
		/* MPEG layer. */
		L = (*pD) & MPEG_LMASK;
		
		/* Bit rate index. */
		pD++;
		
		BR = ( (*pD) >> MPEG_BRSHIFT ) & MPEG_BRMASK;
		
		/* SR index. */
		SR = ( (*pD) >> MPEG_SRSHIFT ) & MPEG_SRMASK ;
		
		/*
		 * Check to validate header.
		 */
		
		/* Emphasis. */
		if (  ( ( (*pD) & MPEG_EMPMASK ) == 2 ) ||
				( V == MPEG_V_RSV ) ||
				( L == MPEG_L_RSV ) ||
				( ( BR == 0 ) || ( BR == 15 ) ) ||
				( SR == 3) )
		{		
			return FALSE;
		}
		
		
		/*
		 * By now, valid header found.
		 */
		V = (V >> MPEG_VSHIFT) & 0x03;
		
		L = (L >> MPEG_LSHIFT) & 0x03;
		
		L--;
		
		BR = brVL[V][L][BR];		

		SR = srV[V][SR];		
		
		/* Padding. for layer2 and 3, slot is one byte long. */
		//if ( L == MPEG_L1 )
		if( L == 2 )
		{		
			padding = ( (*pD) & MPEG_PADMASK )? 4: 0;
		}
		else 
		{		
			padding = ( (*pD) & MPEG_PADMASK )? 1: 0;
		}
		
		/* Potential sync found, caculate frame offset. */		
		if( V == 3 )
		{
			// MPEG version 1.0.
			//multiplier = ( L == MPEG_L1 )? 48000 : 144000;
			multiplier = ( L == 2 )? 48000 : 144000;
		}
		
		else
		{
			//multiplier = ( L == MPEG_L1 )? 24000 : 72000;
			multiplier = ( L == 2 )? 24000 : 72000;
		}
		
		
		tmp = (long)( (long)multiplier * (long)BR);
					
		tmp = (long)((long)tmp/(long)SR);
					
		*pOffset = tmp + padding;
		
		// Ugly!!!, better pass a pointer in.
		Decoder.status.bitRate = (unsigned long)BR*1000L;
		Decoder.status.sampleRate = SR;
		Decoder.status.numChannels = (*pD&0x0c0 == 0x0c0)? 1:2;
		
		return TRUE;
				
	} 

	return FALSE;
}



/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
