/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to get character font width.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "lcd.h"
#include "lcd_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(LCD__charWidth, ".lcd_code")
///
/// Function returns width of the specified character.
///
/// @param ch
///         the specified character.
/// @return
///         width of the specified character.
///
unsigned short LCD__charWidth( unsigned short ch )
{
	unsigned short	width;
		
	LCD_assert((ch&0xff00)==0, LCD__CHARWIDTH);
	
	// Table upper boundary check.
	// Table low boundary assumed to be 0.
	if ( ch > Lcd.font.tabLen ) 
	{
		ch = 0x20; // Always print out a SPACE char if invalid char detected.
	}
	
	/* Read and form address of character ch */
	GEN_readXdata((unsigned long)(Lcd.font.tabAddr + 2 + ch*2), (USHORT*)&Lcd.chAddr, 2);

	/* Get the width of the character */
	GEN_readXdata((unsigned long)Lcd.chAddr, &width, 1);

	return ( width&0x00FF );
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
