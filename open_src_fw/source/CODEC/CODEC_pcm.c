/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides Codec PCM SWI handle.
///
/// <B>REVISION</B>
/// @li 11/03/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "codec.h"
#include "codec_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(CODEC_pcm, ".saram0_3_resident")
///
/// Function serves as the codec pcm task handle to output data to codec DAC.
///
void CODEC_pcm(void)
{
	// If DAC if off, this SWI will be used to bring up data task only.
	// The codec will be synced out of DAC as long as DAC is on.
  	if( Pcm.codecMode == COP_MIC_RECORD )
  	{ 
		// This is the _only_ case that DAC is off.	
		SWI_andn(&SWI_data, 2);

		// To sync on ADC.
		if(PIPE_readFrameNum(&Pcm.pipe) > 0) PIPE_readNext(&Pcm.pipe);
   	}
   	else 
   	{   
		/* did a PCM DMA interrupt occur? */
		if ( Pcm.flag & STARTED_NEXT_BLOCK )
		{		
			// bobris: clear first, so a TX interrupt during the rest is kept.
			Pcm.flag &= ~STARTED_NEXT_BLOCK;
			// Following is to make sure the transmitter works while
			// the DMA4 is disabled, for example, under mp3 play back mode.
			// bobris: in every mode with the DAC on, not only music: with the
			// input interrupt as the second key, CODEC_data ran at the input's
			// phase, and when FM started with that late in the output block it
			// had only a sliver of the 1.45 ms left to fill the next frame (a
			// short glitch on menu redraws). Now it runs right after this, with
			// the whole block; _inputHalf takes the input halves in turn.
			SWI_andn(&SWI_data, 1);
			 	 
			/* yes */

			/* did DMA underflow? */
			if( Pcm.flag & HAVE_NEXT_BLOCK )
			{				
				/* no, ready to write to pcm pipe, let's post data task. */
				SWI_andn(&SWI_data, 2);				
				Pcm.flag &= ~IS_MUTED;
			}
			else 
			{			
				/* underflowed, mute */
				if ( !( Pcm.flag & IS_MUTED) )
				{				
					/* zero pcm block */
					GEN_zeroOut((UINT16 *)Pcm.pipe.RdFrame.Frame, PCM_PIPE_FRAMELEN);

					/* remember that we don't need to zero it again */
					Pcm.flag |= IS_MUTED;
				}
			}

			/* set to load DMA with new data when available */
			Pcm.flag &= ~HAVE_NEXT_BLOCK;
		}

		/* quit if already ready for next block */
		if( Pcm.flag & HAVE_NEXT_BLOCK )	return;

		/* check whether data is available */
		if(PIPE_readFrameNum(&Pcm.pipe) > 0 )
		{			
			/* program DMA reload address */
			HWI_disable();
			
			DMSBAR = DMGSA_SUBADDR;
			DMSBAI = (int)Pcm.pipe.RdFrame.Frame;
			
			HWI_enable();
			
         	PIPE_readNext(&Pcm.pipe);
			
			/* remember that we have it */
			Pcm.flag |= HAVE_NEXT_BLOCK;
		}
		else
		{		
			// Data is not available at this time, post SWI itself to check
			// availability later.
			SWI_post(&SWI_pcm);
		}
	}
}

#pragma CODE_SECTION(CODEC__defaultPcmPut, ".saram0_3_resident")
///
/// Functions serves as the default PCM data put handle.
///
/// @param pcmBuf
///			PCM data buffer.
/// @param len
///			Pending PCM data length in words.
///
void CODEC__defaultPcmPut(int * pcmBuf, int len)
{
	GEN_zeroOut((UINT16*)pcmBuf, len);
}


#pragma CODE_SECTION(CODEC__defaultPcmGet, ".saram0_3_resident")
/// Function serves as the default PCM data get handle.
///
/// @param pcmBuf
///			PCM data buffer.
/// @param len
///			Available PCM data length in words.
///
void CODEC__defaultPcmGet(int * pcmBuf, int len)
{
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
