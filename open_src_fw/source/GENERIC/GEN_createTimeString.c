/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module creates ASCII string of the given time integer value.
///
/// <B>REVISION</B>
/// @li 11/11/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "generic.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(GEN_createTimeString, ".sram0_resident")
///
/// Function creates a time string that is ready to be displayed.
///
/// @param iSecond
///			Time value in seconds.
/// @param str
///			Time string pointer.
/// @return
///			Total number of decimal bits of created time string.
USHORT GEN_createTimeString( ULONG iSecond, char * str )
{     
	USHORT	iSec, iHour, iMin;
	char *	pC = str;

	iSec = (unsigned int)(iSecond%60);
	iMin = (unsigned int)((iSecond/60) % 60);
	iHour = (unsigned int)(iSecond/3600);

	/* start to create the string. */
	if( iHour )
	{	
		pC += GEN_int2ASCII(iHour, pC, FALSE, 0);
		*pC++ = ':';		
		if( iMin < 10 ) *pC++ = '0';
	}	
	
	pC += GEN_int2ASCII(iMin, pC, FALSE, 0);
	*pC++ = ':';
	
	if( iSec < 10 ) *pC++ = '0';
	pC += GEN_int2ASCII(iSec, pC, FALSE, 0);
	
	/* Length does NOT include the terminated NULL. */
	*pC = 0;
	
	return (pC - str);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
