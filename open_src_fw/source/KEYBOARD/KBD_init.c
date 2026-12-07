/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides keyboard initialization function.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "keyboard.h"
#include "../message/message.h"
#include "../generic/generic.h"
#include "../system/sys_cpld.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(KBD_init, ".kbdinit_code")
///
/// Function initializes keyboard interface.
/// 
void KBD_init( void )
{	
	// Timer output off, all GPIO inputs except
    // VCTRL_XMIT and VCTRL_TUNER, SWITCHBANK1, SWITCHBANK2, SWITCHBANK3
   	GPIOCR = 0xcf;  
	
	// Turn off the power to tuner and transmitter
	GPIOSR = 0xc0;	

	// Initialize keybank on off position.
	GPIOSR = GPIOSR | SWITCHBANK1 | SWITCHBANK2 | SWITCHBANK3;  
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
