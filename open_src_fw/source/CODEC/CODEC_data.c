/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides Codec data SWI handle.
///
/// <B>REVISION</B>
/// @li 11/03/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/13/2004 M.GAO	<br>
///		LinkIt style MyFi hidden feature support.
/// @li 05/31/2004 M.GAO	<br>
///		Added mixer support.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "codec.h"
#include "codec_assert.h"
#include "../audio/audio.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static void _sortChannel(int *);
static int * _inputHalf(void);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
int ChannelBuf[BUF_OUTPUTSIZE/2];	/* channel data buffer. */

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(_inputHalf, ".saram0_3_resident")
// bobris: the half of the input buffer that DMA4 is not writing, read from
// its destination address (DMDST4). The old way trusted UPPER_HALF_BUF, which
// CODEC_isrRx flips at each half: one missed or merged interrupt (two halves
// in one) left it the wrong way round for good, and every block then came
// from the half being written: the FM / line-in / mic "laser" warble, set off
// by a key press or the backlight. A half lasts only 1.45 ms. Falls back to
// the flag if the address is outside the buffer.
static int * _inputHalf(void)
{
	unsigned int	i, sa, a;
	unsigned int	base = (unsigned int)BUF_output;

	i = HWI_disable();
	sa = DMSBAR;					/* keep any sub-address in use */
	DMSBAR = DMDST4_SUBADDR;
	a = DMSBAN;
	DMSBAR = sa;
	HWI_restore(i);

	a -= base;
	if(a < BUF_OUTPUTSIZE)
	{
		/* DMA in the upper half: the lower one is complete, and the other way */
		return (a >= BUF_OUTPUTSIZE/2)? &BUF_output[0]: &BUF_output[BUF_OUTPUTSIZE/2];
	}
	return (Pcm.flag & UPPER_HALF_BUF)? &BUF_output[0]: &BUF_output[BUF_OUTPUTSIZE/2];
}

#pragma CODE_SECTION(CODEC_data, ".saram0_3_resident")
///
/// Function serves as the data task handle to fetch data from codec ADC. 
/// Also function checkes to feed data into pcm pipe.
void CODEC_data( void )
{
	PIPE_Obj * 	pPipe = &Pcm.pipe;
	int *		pData;

	// Use input to sync.
	if ( PIPE_writeFrameNum(pPipe) )
	{
		// Check output first.
		#ifdef MIXER_SUPPORT 
		if( Pcm.codecMode & (COP_TUNER|COP_LINE_RECORD|COP_MIC_RECORD|COP_FM_RECORD|COP_AUTOSCAN|COP_ILINK|COP_MUSIC|COP_FMXMIT) )
		#else
		if( Pcm.codecMode & (COP_TUNER|COP_LINE_RECORD|COP_MIC_RECORD|COP_FM_RECORD|COP_AUTOSCAN|COP_ILINK) )
		#endif
		{		
			/* which part of the buffer is valid??? */
			pData = _inputHalf();
			_sortChannel(pData);
			Pcm.getFunc(ChannelBuf, BUF_OUTPUTSIZE/2);
		}	
							
		if( Pcm.codecMode &(COP_MUSIC|COP_FMXMIT|COP_TUNER|COP_LINE_RECORD|COP_FM_RECORD|COP_AUTOSCAN|COP_ILINK) )
		{
			Pcm.putFunc(pPipe->WrFrame.Frame, pPipe->wFrameLen);
		}
		
		/* validate frame. */
		PIPE_writeNext(pPipe);	 	    		
	}
}

#pragma CODE_SECTION(_sortChannel, ".saram0_3_resident")
// Function sorts the interleaved PCM output data.
static void _sortChannel(int * pBuf)
{
	int * 	left 	= &ChannelBuf[0];
	int * 	right 	= &ChannelBuf[BUF_OUTPUTSIZE/4];
	int 	ii 		= BUF_OUTPUTSIZE/4;
	
	do
	{	
		*left++ 	= *pBuf++;		
		*right++ 	= *pBuf++;
	}while(--ii);
} 

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
