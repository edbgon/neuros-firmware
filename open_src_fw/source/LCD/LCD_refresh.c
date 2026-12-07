/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides LCD task handle.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../message/message.h"
#include "lcd.h"
#include "lcd_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
typedef struct
{
	unsigned short *	pD;
	unsigned short		n;
	unsigned short		mask;
	unsigned short		hi;
	unsigned short		tmp;
} LCD_COLS;
extern void LCD__refreshCols(LCD_COLS * x);	// LCD__refreshCols.asm
static void LCD__refresh( const st_RECT *, unsigned short);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
#ifdef LCD_GRAYSCALED_OVLP
BOOL 	lcdOvlped;
st_RECT lcdOvlpRc;
#endif

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(LCD_refreshAll, ".lcd_code")
///
/// Function refreshes the entire LCD display.
///
void LCD_refreshAll( void )
{
	st_RECT rect;
	
	rect.ul.x = rect.ul.y = 0;
	rect.br.x = LCD_XMAX;
	rect.br.y = LCD_YMAX;
	LCD_refresh(&rect);
}


#pragma CODE_SECTION(LCD_update, ".lcd_code")
///
/// Function updates the rectangle dispaly area to LCD.
///
/// @param pRect
///			points to specified rectangle display area.
///
void LCD_update( const st_RECT * pRect )
{
	LCD_assertRect(*pRect, LCD_UPDATE);
 
 	if(SYS_NOTASSERTED())
 	{
		mMSG_send(	lcdMsgQ, LCD_MSG_ID, 
				((pRect->ul.x<<8)&0x0ff00)|pRect->ul.y, 
				((pRect->br.x<<8)&0x0ff00)|pRect->br.y, 
				0);
	}
}

#pragma CODE_SECTION(LCD_refresh, ".lcd_code")
///
/// Function refreshes the rectangle display area immediately.
///
/// @param pRect
///			points to specified rectangle display area.
///
void LCD_refresh( const st_RECT * pRect )
{
	LCD_assertRect(*pRect, LCD_REFRESH);
	
#ifdef LCD_GRAYSCALED_OVLP
	if(TRUE == lcdOvlped)
	{
		if(pRect->ul.x)	LCD__refresh(pRect, 1);
		else
		{ 
			if(0 == pRect->ul.y)
			{
				st_RECT rect;
				LCD_assertRect(lcdOvlpRc, LCD_REFRESH2);

				rect.ul.x = pRect->ul.x;
				rect.ul.y = pRect->ul.y;
				rect.br.x = pRect->br.x;
				rect.br.y = lcdOvlpRc.ul.y-1;
				LCD__refresh(&rect, 2);
				
				rect.ul.x = pRect->ul.x;
				rect.ul.y = lcdOvlpRc.ul.y;
				rect.br.x = lcdOvlpRc.ul.x-1;
				rect.br.y = lcdOvlpRc.br.y;
				LCD__refresh(&rect, 2);

				rect.ul.x = lcdOvlpRc.br.x+1;
				rect.ul.y = lcdOvlpRc.ul.y;
				rect.br.x = pRect->br.x;
				rect.br.y = lcdOvlpRc.br.y;
				LCD__refresh(&rect, 2);
				
				rect.ul.x = pRect->ul.x;
				rect.ul.y = lcdOvlpRc.br.y+1;
				rect.br.x = pRect->br.x;
				rect.br.y = pRect->br.y;
				LCD__refresh(&rect, 3);
				
				LCD__refresh(&lcdOvlpRc, 1);
			}
			else LCD__refresh(pRect, 0);
		}
	}
	else LCD__refresh(pRect, 0);
#else
	LCD__refresh(pRect, 0);
#endif	
}


#pragma CODE_SECTION(LCD__refresh, ".lcd_code")
// Function refreshes LCD display.
#ifdef LCD_GRAYSCALED_OVLP
const short _spg_mask[8] = {0xFF, 0x7F, 0x3F, 0x1F, 0x0F, 0x07, 0x03, 0x01};
const short _epg_mask[8] = {0x80, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC, 0xFE, 0xFF};
#endif
static void LCD__refresh( const st_RECT * pRect, unsigned short ovlpmode )
{
	LCD_COLS			cols;
	unsigned short 		jj, startPG, endPG, startCLM, clmNUM;
	unsigned short 		temp;
	unsigned short * 	pBuf;
	unsigned short *	pD;
	unsigned short		startPGmask, endPGmask, midPGmask;
	unsigned short		pg, pgNum, mask;
	
	// Read to clear port. 
	temp = RS_CTRL;

	// initial display line
	LCD_ACCESS = LCD_CMD__INITIAL_DISPLAY_LINE;
			asm(" nop");	
			asm(" nop");	
			asm(" nop");	
			asm(" nop");	
			asm(" nop");	
	// set initial display line to 00h
	LCD_ACCESS = 0;
			asm(" nop");	
			asm(" nop");	
			asm(" nop");	
			asm(" nop");	
			asm(" nop");	
	
	// locate upper left point address in mbuf.
	pBuf = LCD_mbuf + pRect->ul.x*8 + pRect->ul.y/16;
	
	// get page(line) range.
	startPG = 15 - pRect->ul.y/8;	
	endPG = 15 - pRect->br.y/8 ;	
	
	startPGmask = midPGmask = endPGmask	= 0xff;
#ifdef LCD_GRAYSCALED_OVLP
	if(1 == ovlpmode) // overlapped area display.
	{
		startPGmask = _spg_mask[pRect->ul.y&0x07];
		endPGmask   = _epg_mask[pRect->br.y&0x07];
		midPGmask   = 0xff;
	}
	else if(2 == ovlpmode) // background area display.
	{
		startPGmask = 
		endPGmask   = 
		midPGmask   = 0;
	}
	else if(3 == ovlpmode) // background area with mask.
	{
		startPGmask = 0;
		endPGmask   = 0x0ff&(~_epg_mask[pRect->br.y&0x07]);
		midPGmask   = 0;
	}
#endif

	// Set start/end page mask.
	pgNum       = startPG-endPG+1;
	pg          = startPG;
	mask        = startPGmask;
	
	// get column range.
	startCLM = pRect->ul.x;
	clmNUM = 1+ pRect->br.x - startCLM;
	
	while(pgNum--)
	{
		// Set page address.
		LCD_ACCESS = LCD_CMD__SET_PAGE_ADR | pg;
			asm(" nop");	
			asm(" nop");	
			asm(" nop");	
			asm(" nop");	
			asm(" nop");	
		
		// Set column address
		LCD_ACCESS = LCD_CMD__SET_COLUMN_ADR_MSB | (startCLM>>4);
			asm(" nop");	
			asm(" nop");	
			asm(" nop");	
			asm(" nop");	
			asm(" nop");	
			
		LCD_ACCESS = LCD_CMD__SET_COLUMN_ADR_LSB | (startCLM & 0x0F);;
			asm(" nop");	
			asm(" nop");	
			asm(" nop");	
			asm(" nop");	
			asm(" nop");	

		// Write to set port.
		RS_CTRL = 0; 	
				
		// bobris: the column loop is LCD__refreshCols.asm (on-chip, fixed
		// write spacing).
		cols.pD   = pBuf;
		cols.n    = clmNUM;
		cols.mask = mask;
		cols.hi   = pg & 0x01;
		LCD__refreshCols(&cols);
		if( 0 == (pg&0x01) ) pBuf++;
		
		// Read to clear port. 
		temp = RS_CTRL;		
		
		// Process next page.
		pg--;	
		if(pg == endPG) mask = endPGmask;
		else            mask = midPGmask;	
	} 
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

