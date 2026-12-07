/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides various tuner support routines.
///
/// <B>REVISION</B>
/// @li 11/26/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "../fmxmit/xmit_inc.h"
#include "tuner.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

// Following globals have to be resident in IDATA.
FIR_FILTER FIRDeemphasisLeft;
FIR_FILTER FIRDeemphasisRight;
int FIRDeemphasisLeftTaps[17+1];	// Plus one for input sample, SEE TUNER_DeemphasisFir.asm
int FIRDeemphasisRightTaps[17+1];	// and another one for the tap exit

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(TUNER_control, ".tuner_code")
///
/// Function turns on/off the tuner.
///
/// @param state
///			ON/OFF state.
///
void TUNER_control(int state)
{
	int i;
	i = TUNER_WR;		// always clear the tuner enable line for read.
	i = TUNER_DAT;		// clear tuner data line for read...tristates DAT line.
	if (state)
	/* VCO on */
	{
		GPIOSR = GPIOSR & ~VCTRL_TUNER;
		/* Probably want to add a call to delay microsecond to provide
		   enough time for the rail to become stable */
		TUNER_CLK = 0x0;// tuner clock enable line on.
	}
	else
	/* VCO Off */
	{
		GPIOSR = GPIOSR | VCTRL_TUNER;
		i = TUNER_CLK;	// tuner clock enable line off
	}
}


#pragma CODE_SECTION(TUNER_tune, ".tuner_code")
///
/// Function tunes tuner to given channel.
///
/// @param cmd
///			Tuner tune command.
/// @param channel
///			Tuner target channel.
/// @return
////		Tuned channel.
///
int TUNER_tune(int cmd, int channel)
{
	unsigned int 	TempChannel;
	unsigned long 	Data;
	
	switch (cmd)
	{
		case TUNER_SET:
			TempChannel = channel;
			break;

		case TUNER_DEC:
			TempChannel = channel - 2;
			TempChannel |= 0x1;			// always make sure it's an odd channel
 #if 0
			if (TempChannel < 887) TempChannel = 1079;
 #else
			if (TempChannel < 875) TempChannel = 1079;
 #endif
			break;

		case TUNER_INC:
			TempChannel = channel + 2;
			TempChannel |= 0x1;			// always make sure it's an odd channel
 #if 0
			if (TempChannel > 1079) TempChannel = 881;
 #else
			if (TempChannel > 1079) TempChannel = 875;
 #endif
			break;

		// Ported from 2.28: 0.1 MHz steps (European channel spacing).
		case TUNER_DEC1:
			TempChannel = channel - 1;
			if (TempChannel < 875) TempChannel = 1079;
			break;

		case TUNER_INC1:
			TempChannel = channel + 1;
			if (TempChannel > 1079) TempChannel = 875;
			break;
			
		default:
			return (channel);
	}
	
 #if 0
	if ((TempChannel > 1079) || (TempChannel < 887)) TempChannel = 977;
 #else
	if ((TempChannel > 1079) || (TempChannel < 875)) TempChannel = 977;
 #endif

 #if 0		// 11/06/02	
	Data = TempChannel + 107;
	Data *= 1000;
	Data /= 125;
	asm (" nop");
	asm (" nop");
	asm (" nop");
	asm (" nop");
	asm (" nop");
	asm (" nop");
	asm (" nop");
 #else
	#if 0
	Data = TempChannel + 107;
	Data *= 100000;
	Data /= 16667;
	#else
	Data = 7116 - ((1186 - (TempChannel + 107))*6);
	#endif
 #endif
	
	TUNER__spiWrite(Data);
	return(TempChannel);
}


#pragma CODE_SECTION(TUNER__spiWrite, ".tuner_code")
// Function writes tuner control data through SPI interface.
void TUNER__spiWrite(unsigned long data)
{
	int iTmp, i;
	
	SPI_lock(SYS_FOREVER);
	// clear the clock.  All data is latched in on the rising edge.
	iTmp = SPI_CLK;		
	// clear tuner data line to set to input.
	iTmp = TUNER_DAT;	
	// set write enable pin for write.
	TUNER_WR = 0x0; 

	// On writes, data is shifter out msb first.
	for (i = 0; i < 25; i++)
	{
		iTmp = SPI_CLK;
		#if 1
			if(data & 0x1000000) TUNER_DAT = 0x0;
			else iTmp = TUNER_DAT;
			data <<= 1;
		#else
			if (data & 0x1) TUNER_DAT = 0x0;
			else iTmp = TUNER_DAT;
			data >>= 1;
		#endif

		SYS_delayMicrosecond(2);
		SPI_CLK = 0x0;
		SYS_delayMicrosecond(2);
	}

	// clear SPI clock
	iTmp = SPI_CLK;			
	// clear the DATA line, set to input.
	iTmp = SPI_DATA;		
	
	// clear the DATA line on the tuner to set to input
	iTmp = TUNER_DAT;		
	// put tuner in read mode.
	iTmp = TUNER_WR;		
	SPI_unlock();
}

#pragma CODE_SECTION(TUNER__spiReadStatus, ".tuner_code")
// Function reads back tuner status through SPI interface.
int TUNER__spiReadStatus(void)
{
	int iTmp;
	int status = 0;
	
	SPI_lock(SYS_FOREVER);
	// clear the clock.  All data is latched in on the rising edge.
	iTmp = SPI_CLK;		
	// clear tuner data line to set to input.
	iTmp = TUNER_DAT;	

	/* This simply reads the MONO/STEREO bit based on the clock to
	   determine whether the tuner is locked and whether it is in
	   STEREO or MONO
	   CLK   MO/ST
	   0     0 stereo
	   0     1 mono
	   1     0 tuned
	   1     1 not tuned
	 */
	// First assume the clock is low
	iTmp = TUNER_MOST & 0x1;
	if (!(iTmp)) status |= TUNER_STATUS_STEREO;
	else 		 status &= ~TUNER_STATUS_STEREO;
	
	// Set the tuner clock.
	#if 0
		TUNER_CLK = 0x0;	
	#else
		SPI_CLK = 0x00;
	#endif
	
	// wait for line to settle out
	SYS_delayMicrosecond(10000);	
	iTmp = TUNER_MOST & 0x1;

	if (!(iTmp)) status |= TUNER_STATUS_LOCKED;
	else 		 status &= ~TUNER_STATUS_LOCKED;

	// clear the tuner clock
	#if 0
		iTmp = TUNER_CLK;		
	#else
		iTmp = SPI_CLK;
	#endif

	status |= TUNER_STATUS_VALID;
	
	SPI_unlock();
	return status;
}


//#pragma CODE_SECTION(TUNER_initFIR, ".tuner_code")
#pragma CODE_SECTION(TUNER_initFIR, ".sram0_resident")
///
/// Function initializes the FIR filter controls.
///
void TUNER_initFIR(void)
{
	unsigned int i;
	
	FIRDeemphasisRight.Length = FIRDeemphasisLeft.Length = 0;	
	FIRDeemphasisRight.Coeff = FIRDeemphasisLeft.Coeff = NULL;
	
	// These are the only pointers used in the structure for FIR_PreemphasisFIR
	FIRDeemphasisLeft.Delay = 	&FIRDeemphasisLeftTaps[sizeof(FIRDeemphasisLeftTaps)-2];
	FIRDeemphasisRight.Delay = 	&FIRDeemphasisRightTaps[sizeof(FIRDeemphasisRightTaps)-2];
	for (i = 0; i < sizeof(FIRDeemphasisLeftTaps); i++)	
	{
		FIRDeemphasisLeftTaps[i] = FIRDeemphasisRightTaps[i] = 0;
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
