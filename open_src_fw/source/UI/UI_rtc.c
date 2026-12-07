/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides GUI level RTC support routines.
///
/// <B>REVISION</B>
/// @li 12/22/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "ui.h"
#include "ui_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/


/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_readRTC, ".sram0_resident")
///
/// Function reads back the RTC time in UI format.
///
/// @param pDateTime
///			GUI date time structure pointer.
///
void UI_readRTC( st_DATETIME * pDateTime )
{
	st_TIME 	t;
	RTC_readTime(&t);
			
	pDateTime->month = RTC_BCD2INT(MONTH, t.Month);
	pDateTime->day = RTC_BCD2INT(DAY, t.Day);
			

	/* High bits of year are stored away in E2ROM. */
	pDateTime->year	= (sysParam.year/100)*100	+ RTC_BCD2INT(YEAR, t.Year);
	pDateTime->hour = RTC_BCD2INT(HOUR, t.Hour);

	// be careful at the boundry
	if(pDateTime->hour > 12 )
	{	
		pDateTime->am = 0;	
		pDateTime->hour -= 12;
	}
	else 
	{	
		// 12:00 in 24 hr is 12:00pm in 12 hr
		if ( pDateTime->hour == 12 )
			pDateTime->am = 0;
		else 
		{		
			// 00:00 is 12:00am in 12 hr
			if ( pDateTime->hour == 0 )
				pDateTime->hour = 12;
				
			pDateTime->am = 1;
		}
	}
		
	pDateTime->minute = RTC_BCD2INT(MINUTE, t.Minute);
}


#pragma CODE_SECTION(UI_currentTimeString, ".sram0_resident")
///
/// Function creates a string for current RTC date time and returns the string
/// length in words. String takes the following format,
///		MO-DY-YR HR-MI-SE AM/PM
///
/// It is the caller's responsibility to make sure string buffer is big
/// enough to hold the entire time string.
///
/// @param str
///			Time string buffer.
/// @return
///			Time string length in words.
///
UINT UI_currentTimeString( char * str )
{
	st_TIME 	t;
	int	length = 0;
	
	RTC_readTime(&t);
	
	t.Month &= 0x1F;	
	*str++ = (t.Month >> 4) + 0x30;
	*str++ = (t.Month & 0x0F) + 0x30;
	*str++ = '-';
	length += 3;
	
	t.Day &= 0x3F;
	*str++ = (t.Day >> 4) + 0x30;
	*str++ = (t.Day & 0x0F) + 0x30;
	*str++ = '-';
	length += 3;
	
	*str++ = (t.Year >> 4) + 0x30;
	*str++ = (t.Year & 0x0F) + 0x30;
	*str++ = ' ';
	length += 3;

	t.Hour &= 0x3F;
	*str++ = (t.Hour >> 4) + 0x30;
	*str++ = (t.Hour & 0x0F) + 0x30;
	*str++ = '-';
	length += 3;

	t.Minute &= 0x7F;
	*str++ = (t.Minute >> 4) + 0x30;
	*str++ = (t.Minute & 0x0F) + 0x30;
	*str++ = '-';
	length += 3;
	
	t.Second &= 0x7F;
	*str++ = (t.Second >> 4) + 0x30;
	*str = (t.Second & 0x0F) + 0x30;
	length += 2;
	
	return length;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
