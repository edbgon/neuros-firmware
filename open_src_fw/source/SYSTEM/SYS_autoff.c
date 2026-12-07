/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides system autooff managment routines.
///
/// <B>REVISION</B>
/// @li 10/29/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/27/2004 M.GAO	<br>
///		Fixed typo of 1 hour timer constant.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../fat/fat.h"
#include "../timer/timer.h"
#include "sys_main.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(SYS_autoffEnable, ".sram0_resident")
///
/// Function checks to enable system auto off feature.
///
void SYS_autoffEnable( void )
{
	UINT32 autoffTime[] = {15000,30000,45000,90000,180000};
	USHORT autoff = sysParam.autoOffTime;
	switch(autoff)
	{
		case 1: // off.
		{
			return;
		}
		case 2: // 5mins
		case 3: // 10mins
		case 4: // 15mins
		case 5: // 30mins
		case 6: // 1hr.
		{
			TMR_create(TMR_AUTOFF, autoffTime[autoff-2], TSHUTDOWN, 0, NO_RELOAD);
		}
	}
}


#pragma CODE_SECTION(SYS_autoffDisable, ".sram0_resident")
///
/// Function checks to disable system auto off feature.
///
void SYS_autoffDisable( void )
{
	TMR_delete(TMR_AUTOFF);
}


#pragma CODE_SECTION(SYS_autoffReset, ".sram0_resident")
///
/// Function resets the auto off timer.
///
void SYS_autoffReset( void )
{
	TMR_reset(TMR_AUTOFF);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
