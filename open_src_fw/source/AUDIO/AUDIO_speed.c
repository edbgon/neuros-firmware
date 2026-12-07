/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2004 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the audio speed control interface.
///
/// <B>REVISION</B>
/// @li 03/16/2004 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "../message/message.h"
#include "../ui/playQ.h"
#include "audio.h"

#ifdef DJ_SUPPORT
/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

#pragma DATA_SECTION( firbufL, 		".idata_speed")
#pragma DATA_SECTION( firbufR, 		".idata_speed")
#pragma DATA_SECTION( tmpSample, 	".idata_speed")
#pragma DATA_SECTION( speedL, 		".idata_speed")
#pragma DATA_SECTION( speedR, 		".idata_speed")
#pragma DATA_SECTION( sampleCount, 	".idata_speed")
#pragma DATA_SECTION( samplePtr, 	".idata_speed")
#pragma DATA_SECTION( speed, 		".idata_speed")
#pragma DATA_SECTION( actvRate, 	".idata_speed")
#pragma DATA_SECTION( scale,		".idata_speed")
//#pragma DATA_SECTION( scaleStep, 	".idata_speed")
#pragma DATA_SECTION( curScaleStep, ".idata_speed")
#pragma DATA_SECTION( speedFlag, 	".idata_speed")

#define TAPS   		27
#define UPSAMPLING 	2
#define USRATE    	44100

int speedCoeff[TAPS];
int firbufL[64*UPSAMPLING+TAPS+1];
int firbufR[64*UPSAMPLING+TAPS+1];
int tmpSample[4];
int speedL[(64+64)*UPSAMPLING];
int speedR[(64+64)*UPSAMPLING];

unsigned int speedFlag;
unsigned int scale;
//unsigned int scaleStep;
unsigned int curScaleStep;
unsigned int sampleCount;
unsigned int samplePtr;
unsigned int speed;
unsigned int actvRate;
unsigned int newSpeed;

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(AUDIO_speedInit, ".decoder_code")
///
/// Function initializes the speed interface.
///
void AUDIO_speedInit(void)
{
	unsigned int outRate;
	
	sampleCount = 0;
	samplePtr   = 0;
	speed       = NORMAL_SPEED;
	newSpeed    = sysParam.speed;
	actvRate    = 44100;
	
	GEN_zeroOut((UINT16*)firbufL, 64+TAPS+1);
	GEN_zeroOut((UINT16*)firbufR, 64+TAPS+1);
	
	// Reload coefficient table.
	AUDIO_speedLoadCoeff();
	
	// Check to reset SRC.
	outRate = (NORMAL_SPEED != speed)? USRATE: 44100;
	if(actvRate != outRate)
	{
		ASRC_init(&LeftSRC, LeftSRC.inSize, LeftSRC.outSize, LeftSRC.inRate, (long)outRate);
		ASRC_init(&RightSRC, RightSRC.inSize, RightSRC.outSize, RightSRC.inRate, (long)outRate);
	  	actvRate = outRate;
	}
}

#pragma CODE_SECTION(AUDIO_speedIsOutputBufferFull, ".decoder_code")
///
/// Function checks to see if speed output buffer is full.
///
/// @return
///			1 if full, otherwise 0.
///
int  AUDIO_speedIsOutputBufferFull(void)
{
	unsigned int outRate;
	
	if(sampleCount >= 64) 
	{
		sampleCount -= 64;
		return 1;
	}

	// Check to reset SRC.
	outRate = (NORMAL_SPEED != speed)? USRATE: 44100;
	if(actvRate != outRate)
	{
		ASRC_init(&LeftSRC, LeftSRC.inSize, LeftSRC.outSize, LeftSRC.inRate, (long)outRate);
		ASRC_init(&RightSRC, RightSRC.inSize, RightSRC.outSize, RightSRC.inRate, (long)outRate);
	  	actvRate = outRate;
	}
	
	return 0;		
}

#endif
/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
