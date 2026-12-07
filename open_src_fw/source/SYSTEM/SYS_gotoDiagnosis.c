/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides detection algorithm to bring up system diagnosis menu.
///
/// <B>REVISION</B>
/// @li 09/24/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "sys_hardware.h"
#include "../keyboard/keyboard.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(SYS_gotoDiagnosis, ".sram0_resident")
///
/// Function detects the keyboard to tell if diagnosis mode is requested by
/// user. At power up, if PRESET1, PRESET5, and PLAY are simultaneously held,
/// system will go to diagnosis mode.
/// 
/// @return
///        TRUE if diagnosis mode is detected, otherwise FALSE.
///
BOOL SYS_gotoDiagnosis( void )
{	
	//if( KBD_isKeyDown(KPLAY) == TRUE )
	{
		if( KBD_isKeyDown(KPRESET1) == TRUE )
		{
			if( KBD_isKeyDown(KPRESET5) == TRUE ) 
			{
				return TRUE;
			}
		}
	}
    return FALSE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
