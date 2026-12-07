/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides the system delay support functions.
///
/// <B>REVISION</B>
/// @li 09/24/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "sys_delay.h"
#include "sys_clock.h"

/*-- LOCAL DEFINITIONS -------------------------------------------------------*/

/*-- STATIC DATA -------------------------------------------------------------*/

/*-- GLOBAL DATA -------------------------------------------------------------*/

/*-- FUNCTIONS ---------------------------------------------------------------*/
#pragma CODE_SECTION(SYS_delayMicrosecond, ".sram0_resident")
/// 
/// Function performs a specific delay based on the system timer rate.  This 
/// is important since this function can be interrupted or the system clock can 
/// vary resulting in durations that are longer or shorter than anticipated.
///
/// @param lDuration
///        duration in micro-second.
///
void SYS_delayMicrosecond(long lDuration)
{
	long Delay;	
	
	UINT32 CPU_clock = SYS_getCPUClock();

	UINT16 CurrentPeriod, OldPeriod, TDDR;
    
	OldPeriod = TIM;     	
		
	TDDR = TCR & 0x0f;     	

	Delay = ((CPU_clock / 16384) / (TDDR + 1) * lDuration) / (1000000/16384);
    
    while (Delay > 0)
    {
		CurrentPeriod = TIM;
		
		if (OldPeriod < CurrentPeriod){
		
			Delay -= (OldPeriod + ( PRD - CurrentPeriod));
		}
		else {
		
	    	Delay -= (OldPeriod - CurrentPeriod);
	    }
    	
    	OldPeriod = CurrentPeriod;
    }
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
