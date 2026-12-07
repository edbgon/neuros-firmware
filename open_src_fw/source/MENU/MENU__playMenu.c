/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the music playbck menu.
///
/// <B>REVISION</B>
/// @li 11/03/2003 M.GAO	<br>
///     Initial creation.
/// @li 05/15/2004 M.GAO	<br>
///		Added text scrolling support.

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"
#include "../timer/timer.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
// bobris: every name line on Now Playing scrolls when it is too long, not
// only the second one: first (big) line, second line, album, genre/playlist.
#define PLAY_SCROLL_NUM	4
static const unsigned short playScrollFld[PLAY_SCROLL_NUM] = { 2, 3, 4, 12 };
static int playScroll[PLAY_SCROLL_NUM];	// -1 = fits, else 7.. = scroll step

//#pragma CODE_SECTION(MENU__createPlayMenu, ".play_code")
#pragma CODE_SECTION(MENU__createPlayMenu, ".sram3_resident")
///
/// Function creates a standard player display. 
///
/// @param menu
///			Menu handle.
///
void MENU__createPlayMenu(HMENU menu ) 
{
	st_MENUTMPLT * 	pTmplt;
	st_FIELD *		pFld;
	st_RECT 		rect;
	st_PLAYMENU *	pPlay;
	char			str[16];
	
	/* Create the generic part. -----------------------------------------------*/
	MENU__create(menu);

	/* Load display pattern template. -----------------------------------------*/
	pTmplt = &MENU_regist[menu].tmplt;
	pPlay  = (st_PLAYMENU*)&pTmplt->share;

	#ifndef NO_TEXT_SCROLLING
	{
		st_LCDINFO 		info;
		unsigned short	ii;
		BOOL			any = FALSE;
	
		for(ii = 0; ii < PLAY_SCROLL_NUM; ii++)
		{
			pFld = &pTmplt->fld[playScrollFld[ii]];
			playScroll[ii] = -1;
			if(0 == pFld->dptr) continue;
			LCD_printFld(pFld, &info);
			if(info.num + 2 < LCD__dataLen(pFld->dptr) )
			{
				// Scroll needed.
				playScroll[ii] = 7;
				any = TRUE;
			}
		}
		pPlay->scrollCount = any ? 7 : -1;
		if(any) TMR_create(TMR_TXTSCROLL, 12, TTXTSCROLL, 0, AUTO_RELOAD);
		else    TMR_delete(TMR_TXTSCROLL);
	}
	#endif
	
	GEN_createTimeString(pPlay->time, str);
	pFld       = &pTmplt->fld[14];
	pFld->dptr = (ULONG)str;
	LCD_printFld(pFld, NULL);
		
	/* Create value bar to display time remained. -----------------------------*/
	pFld = &pTmplt->fld[10];
	
	rect.ul.x = 
	rect.ul.y = 0;
	rect.br.x = pFld->rc.br.x - pFld->rc.ul.x + 1;
	rect.br.y = pFld->rc.br.y - pFld->rc.ul.y + 1;
	
	pPlay->vbar = MENU__vbarInit(menu, 
								&pFld->rc.ul, 
								&rect, 
								0, 
								pPlay->time, 
								3, 
								0);
	
}

// bobris: characters between the end of a scrolling line and its repeat.
#define SCROLL_GAP	4

#pragma CODE_SECTION(_reverse, ".sram3_resident")
// bobris: reverse p[from..to-1] in place (used to rotate the scroll text).
static void _reverse(unsigned short * p, unsigned short from, unsigned short to)
{
	unsigned short tmp;
	while(from + 1 < to)
	{
		to--;
		tmp = p[from]; p[from] = p[to]; p[to] = tmp;
		from++;
	}
}

//#pragma CODE_SECTION(MENU__playMenuAction, ".play_code")
#pragma CODE_SECTION(MENU__playMenuAction, ".sram3_resident")
///
/// Function serves as the play MENU action handle.
///
/// @param menu
///			Menu handle.
/// @param actID
///			List menu action ID.
///
void MENU__playMenuAction( HMENU menu, MENUACTION actID) 
{
	st_MENUTMPLT *	pTmplt;
	st_PLAYMENU *	pPlay;
	
	/* Load display pattern template. -----------------------------------------*/
	pTmplt = &MENU_regist[menu].tmplt;
	pPlay  = (st_PLAYMENU*)&pTmplt->share;

	#ifndef NO_TEXT_SCROLLING
	if(MENU_TXTSCROLL == actID)
	{
		unsigned short line;
		if(-1 == pPlay->scrollCount) return;
		for(line = 0; line < PLAY_SCROLL_NUM; line++)
		{
			if(-1 == playScroll[line]) continue;
			if(++playScroll[line] >= 8)
			{
				// bobris: endless scrolling. The line runs on as
				// "text<gap>text<gap>..." instead of jumping back to the
				// start (and pausing) once its end is visible.
				st_LCDINFO 		info;
				st_FIELD		fld;
				unsigned short	buf[LCD_STR_DATABUF_SZ];				
				unsigned short	offset, len, total, n, ii;

				fld = pTmplt->fld[playScrollFld[line]];
				n = LCD__loadData(buf, LCD_STR_DATABUF_SZ, fld.dptr);
				if(n > LCD_STR_DATABUF_SZ) n = LCD_STR_DATABUF_SZ;
				for(len = 0; (len < n) && buf[len]; len++);
				if(len > LCD_STR_DATABUF_SZ - 1 - SCROLL_GAP)
					len = LCD_STR_DATABUF_SZ - 1 - SCROLL_GAP;
				if(0 == len) continue;
				total = len + SCROLL_GAP;
				
				offset = playScroll[line] - 8;
				if(offset >= total)
				{
					// One full lap: carry on from the start, no pause.
					playScroll[line] = 8;
					offset = 0;
				}
				
				// buf = text + gap, rotated left by offset, then repeated to
				// fill the buffer (the field shows as much as fits).
				for(ii = len; ii < total; ii++) buf[ii] = ' ';
				_reverse(buf, 0, offset);
				_reverse(buf, offset, total);
				_reverse(buf, 0, total);
				for(ii = total; ii < LCD_STR_DATABUF_SZ - 1; ii++) buf[ii] = buf[ii - total];
				buf[LCD_STR_DATABUF_SZ - 1] = 0;
				
				fld.dptr = (unsigned long)buf;
				LCD_setPen(NULL);
				LCD_setBrush(NULL);
				{
					// bobris: the big first line's box shares its bottom row
					// with the second line; only blank the rows that are ours.
					st_RECT clr = fld.rc;
					if((0 == line) && (clr.br.y >= pTmplt->fld[3].rc.ul.y))
						clr.br.y = pTmplt->fld[3].rc.ul.y - 1;
					LCD_drawRect(&clr);
				}
				LCD_printFld(&fld, &info);
				// ...and repaint a second line that is not scrolling itself.
				if((0 == line) && (-1 == playScroll[1]) && pTmplt->fld[3].dptr)
					LCD_printFld(&pTmplt->fld[3], &info);
			}
		}
		return;
	}	
	#endif
}
/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
