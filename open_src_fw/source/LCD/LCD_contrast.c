/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides LCD contrast management function.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "lcd.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(LCD_contrast, ".lcd_code")
///
/// Function controls the LCD contrast.
///
/// @param contrast
///        LCD contrast value to be set.
///
void LCD_contrast( unsigned int contrast )
{
	unsigned int	temp;
	
	/* Read to clear port to send LCD commands. */
	temp = RS_CTRL;
	asm(" nop");
	
	LCD_ACCESS = LCD_CMD__VOLUME_REGISTER;	
	LCD_ACCESS = contrast + LCD_CONTRAST_OFFSET;	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
