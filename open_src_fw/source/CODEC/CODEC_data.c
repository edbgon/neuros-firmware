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
static unsigned int _dmaRx(void);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
int ChannelBuf[BUF_OUTPUTSIZE/2];	/* channel data buffer. */

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(_dmaRx, ".saram0_3_resident")
// bobris: DMA4's destination address (DMDST4) as an offset into BUF_output.
static unsigned int _dmaRx(void)
{
	unsigned int	i, sa, a;

	i = HWI_disable();
	sa = DMSBAR;					/* keep any sub-address in use */
	DMSBAR = DMDST4_SUBADDR;
	a = DMSBAN;
	DMSBAR = sa;
	HWI_restore(i);
	return a - (unsigned int)BUF_output;
}

static int rxNext = -1;			/* half to take next: 0 lower, 1 upper; -1 not yet */

#pragma CODE_SECTION(_inputHalf, ".saram0_3_resident")
// bobris: the next complete half of the input buffer.
// - Not UPPER_HALF_BUF alone: CODEC_isrRx flips it at each half, and one
//   missed or merged interrupt left it the wrong way round for good (every
//   block from the half being written: the FM / line-in / mic "laser").
// - Not DMDST4 alone either (fmhalf..pipe3): when FM started with the input
//   and output interrupts nearly in step, the moment CODEC_data runs jitters
//   around the input's half boundary, and taking "the half not being written"
//   then repeated one half and skipped the next, half the time, until FM was
//   restarted (tools/pcmmodel/halves.py).
// So the halves are taken strictly in turn, and DMDST4 only checks it: if the
// half due is still being written and nearly done, wait for it (at most
// HALF_NEAR words, ~0.2 ms); if it is far from done, we are a whole half
// early, so repeat the last one and keep the turn. Falls back to the flag if
// the address is outside the buffer (DMA4 off).
#define HALF		(BUF_OUTPUTSIZE/2)
#define HALF_NEAR	16
static int * _inputHalf(void)
{
	unsigned int	a, n;
	int				w, h;

	a = _dmaRx();
	if(a >= BUF_OUTPUTSIZE)
		return (Pcm.flag & UPPER_HALF_BUF)? &BUF_output[0]: &BUF_output[HALF];

	w = (a >= HALF);				/* half being written */
	if(rxNext < 0) rxNext = !w;
	if(rxNext == w)
	{
		if((a & (HALF-1)) >= HALF - HALF_NEAR)
		{
			/* nearly done: wait for DMA4 to leave it (bounded) */
			for(n = 2000; n && (_dmaRx() >= HALF) == w; n--) ;
			h = rxNext;
		}
		else
		{
			return w? &BUF_output[0]: &BUF_output[HALF];	/* early: repeat the last half */
		}
	}
	else
		h = rxNext;
	rxNext = !h;
	return h? &BUF_output[HALF]: &BUF_output[0];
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
