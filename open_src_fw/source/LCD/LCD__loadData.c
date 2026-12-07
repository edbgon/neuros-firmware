/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to load display data into ram.
///
/// <B>REVISION</B>
/// @li 10/01/2003 M.GAO	<br>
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
#pragma CODE_SECTION(LCD__loadData, ".lcd_code")
///
/// Function loads LCD display data into internal display data buffer.
/// 
/// @param pD
///			Internal display data buffer.
/// @param bufLen
///			maximum data buffer length.
/// @param contrast
///			Original display data pointer.
/// @return
///			Number of data words read.
///
unsigned short LCD__loadData( unsigned short * pD, unsigned short bufLen, unsigned long dptr )
{	
	unsigned short count;
	unsigned short ii;
	unsigned short * pS;
	
	// Check to unpack if necessary. 
	// !!!NOTE!!!
	// This algorithm will not work when language other than English
	// is used. In that case we'll need to add font check here as well.
//	LCD_assert((unsigned int)((unsigned long)pD&dptr), LCD__LOADDATA);
	
	count = GEN_readXstr(dptr, pD, bufLen);
	LCD_assert(count<=bufLen, LCD__LOADDATA2);
	
	if( (*pD) & 0xFF00 )
	{	
		count = (count>bufLen/2)? bufLen/2 : count;
		
		pS = pD+count-1;
		pD = pD+count*2-1;
		
		/* unpack string. */
		ii = count;
		while(ii--)
		{
			*pD-- = *pS&0x0ff;
			*pD-- = *pS-->>8;
		}		
		count <<= 1;
	}
	
	return count;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
