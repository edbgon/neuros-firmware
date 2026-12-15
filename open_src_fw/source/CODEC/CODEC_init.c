/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to initialize Codec hardware.
///
/// <B>REVISION</B>
/// @li 11/03/2003 M.GAO	<br>
///     Initial creation.
/// @li 03/22/2004 M.GAO	<br>
///		Allocate PCM pipe in static buffer to minimize HEAP usage.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "codec.h"
#include "codec_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
st_PCM Pcm;   
// bobris: two frames, as Neuros had. CODEC_config queues the first two
// frames in a way that only works with two (a three-frame try, pipe3, wrote
// into the frame being played on every block: the FM laser).
#define PCM_PIPE_FRAMES	2
int pcmPipeBuf[(PCM_PIPE_FRAMELEN+2)*PCM_PIPE_FRAMES];

#pragma DATA_SECTION(BUF_output, ".cirbuf")
/* Circular Buffer, needs to be aligned. */
int BUF_output[BUF_OUTPUTSIZE];          

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(CODEC_init, ".sram0_resident")
///
/// Function initializes Codec hardware interface.
///
void CODEC_init( void )
{
	// Reset Codec.
	SPI_lock(SYS_FOREVER);
	
	// Shut down MyFi.
	GPIOSR = GPIOSR | VCTRL_XMIT;
	
	CODEC__spiWrite(AIC23REG_RESET|0x1FF);
	CODEC__spiWrite(AIC23REG_PWRDOWN | 0x01FF);
	CODEC__spiWrite(AIC23REG_RESET);
	CODEC__spiWrite(AIC23REG_LHDPHONE | 0x100);
	SPI_unlock();
	
	/* Zero out pcm globals. */
	GEN_zeroOut( (UINT16 *)&Pcm, sizeof(st_PCM) ); 	
	
	/* Create pcm pipe, this pipe will be resident as long as device is on. */
	if( PIPE_init( &Pcm.pipe, PCM_PIPE_FRAMELEN, PCM_PIPE_FRAMES, 
				pcmPipeBuf, (PCM_PIPE_FRAMELEN+2)*PCM_PIPE_FRAMES ) == 0 ) SYS_die(CODEC_INIT);    

	Pcm.codecMode 	= COP_POWERDOWN;
	Pcm.flag 		= 0;
	Pcm.getFunc		= 
	Pcm.newGetFunc  = CODEC__defaultPcmGet;
	Pcm.putFunc		= 
	Pcm.newPutFunc  = CODEC__defaultPcmPut;
	CODEC_WARMUP();
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
