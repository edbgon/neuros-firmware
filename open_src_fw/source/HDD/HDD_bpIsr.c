/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides the HDD backpack interrupt service routine.
///
/// <B>REVISION</B>
/// @li 10/16/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "hdd.h"
#include "hdd_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/

#pragma CODE_SECTION(HDD_bpIsr, ".hdd_code")
/// 
/// Function serves as the HDD backpack ISR.
/// 
void HDD_bpIsr( void )
{
#ifdef USB20_SUPPORT
	// Check backpack ID for safe.
	if(SYS_is20HDD())
	{
		if ( HDD_REGSEL & BP_MASK_VBUS )
		{
			SYS_usb20Plugged();
		}
		else 
		{
			SYS_usb20Unplugged();		
		}
	}
#endif
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
