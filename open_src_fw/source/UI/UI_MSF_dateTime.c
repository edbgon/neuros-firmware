/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides date time menu support.
///
/// <B>REVISION</B>
/// @li 12/22/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "../system/sys_main.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
//#pragma CODE_SECTION(UI_MENU_dateTime, ".datetime_code")
#pragma CODE_SECTION(UI_MENU_dateTime, ".sram1_resident")
///
/// Funciton sets up the date time setup menu display. 
void UI_MENU_dateTime( void ) 
{			
	st_DATETIME datetime;
	
	/* Read back current time. */
	UI_readRTC(&datetime);

	/* Set up menu buffer. */
	MENU_buf[0] = DP_DATETIME;
			
	MENU_buf[1] = datetime.month;
	MENU_buf[2] = datetime.day;
	MENU_buf[3] = datetime.year;
	MENU_buf[4] = datetime.hour;
	MENU_buf[5] = datetime.minute;
	MENU_buf[6] = datetime.am;
	MENU_buf[7] = 1; // Active item.
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
