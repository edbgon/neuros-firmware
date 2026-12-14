/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides CODEC interrupt service routines.
///
/// <B>REVISION</B>
/// @li 12/17/2003 M.GAO	<br>
///     Initial creation, the ASM version takes too much code space.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "codec.h"
#include "codec_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(CODEC_isrTx, ".saram0_3_resident")
///
/// Function serves as the transmitter ISR.
///
void CODEC_isrTx( void )
{
   	//Set flag to start next block
   	// bobris: set, not toggled. DMA3 interrupts once per finished block
   	// (autoinit, end of block), so the flag means "a block has started,
   	// load the next one". Toggled, two interrupts before CODEC_pcm ran
   	// cancelled out: no new frame was loaded and the DMA kept replaying one
   	// block until another double put it right (FM glitch for a while,
   	// then fine). Now a late CODEC_pcm costs at most one repeated block.
   	Pcm.flag |= STARTED_NEXT_BLOCK;
    SWI_post(&SWI_pcm);
}
        
#pragma CODE_SECTION(CODEC_isrRx, ".saram0_3_resident")
///
/// Function serves as the receiver ISR.
///
void CODEC_isrRx( void )
{
	// Set flag to indicate Buffer position
    Pcm.flag ^= UPPER_HALF_BUF;
    SWI_andn(&SWI_data, 1);
    SWI_post(&SWI_pcm);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
