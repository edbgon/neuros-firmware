/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to read back LCD display data.
///
/// <B>REVISION</B>
/// @li 10/06/2003 M.GAO	<br>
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
#pragma CODE_SECTION(LCD_rdRect, ".lcd_code")
///
/// Function reads back rectangle area display data in LCD image buffer,
/// together with LCD_wrRect(...), application can directly manipulate the 
/// image buffer data.
///
/// @param pRect
///			Rectangle read.
/// @param pRdBuf
///			Display data pointer if not NULL. (if NULL, function will automatically
///			allocate buffer.)
/// @return
///			Display data pointer.
///
unsigned short * LCD_rdRect( const st_RECT * pRect, unsigned short * pRdBuf )
{
	unsigned short * 	pD;
	unsigned short *	pT;
	unsigned short * 	pBuf;
	unsigned short *	pTmp;
	unsigned short		len;
	unsigned short 		clmNum, clmWords;
	unsigned short 		preshift, nextshift;
	unsigned short		ulX, ulY, brX, brY;	
	
	LCD_assertRect(*pRect, LCD_RDRECT);

	ulX = pRect->ul.x;
	ulY = pRect->ul.y;
	brX = pRect->br.x;
	brY = pRect->br.y;
	
	// Calculate the start word. 
	pBuf = LCD_mbuf+ulX*8 + ulY/16;

	preshift = ulY&0x0F;
	nextshift = 16 - preshift;

	// Calculate total words per column.
	clmWords = ((brY-ulY)>>4) + 1;

	// Calculate total column numbers.
	clmNum = brX-ulX+1;
	
	len = clmNum*clmWords;

	if(pRdBuf == NULL)
	{
#ifndef LCD_USEXDATA	
		pD  = (unsigned short *)malloc(len+1);
#else
		pD  = (unsigned short *)nalloc(len+1);
#endif
		if( NULL == pD ) SYS_die(LCD_RDRECT);
	}
	else pD = pRdBuf;
	
	*pD = len;
	pT = pD+1;
	
	// Read buffer while column crosses word boundary.
	for(ulX = 0; ulX < clmNum; ulX++ )
	{
		pTmp = pBuf;
		for(ulY = 0; ulY < clmWords; ulY++)
		{
			*pT = *pBuf<<preshift;
			pBuf++;
			*pT |= *pBuf>>(nextshift);
			pT++;
		}			
		pBuf = pTmp+8;		
	}
		
	return pD;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
