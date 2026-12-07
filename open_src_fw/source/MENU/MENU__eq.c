/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the EQ menu.
///
/// <B>REVISION</B>
/// @li 12/20/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"
#include "../system/sys_main.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define SPACE_BETWEEN_ICON_AND_EQBARBOTTOM 		(2)									
static void _displayActiveEQIcon(st_MENUTMPLT *);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU__createEqMenu, ".menu_code")
///
/// Function creates the EQ menu display. 
///
/// @param menu
///			Menu handle.
///
void MENU__createEqMenu(HMENU menu ) 
{
	st_MENUTMPLT * 	pTmplt;
	st_FIELD *		pFld;
	st_EQMENU *		pEqMenu;
	st_RECT			rect;
	int *			p;
	int 			ii;

	/* Load display pattern template. -----------------------------------------*/
	pTmplt  = &MENU_regist[menu].tmplt;
	pEqMenu = (st_EQMENU *)&pTmplt->share;
			
	/* Create the generic part. -----------------------------------------------*/
	MENU__create(menu);	
	
	rect.ul.x = 	
	rect.ul.y = 0;
	pFld      = &pTmplt->fld[1];
	p         = pEqMenu->pEq;
	// create five value bars.
	for(ii = 0; ii < EQBAR_MAXNUM; ii++)
	{
		/*Width of bar*/
		rect.br.x = pFld->rc.br.x - pFld->rc.ul.x + 1;
		/*Height of bar*/
		rect.br.y = pFld->rc.br.y - pFld->rc.ul.y + 1;
	
		pEqMenu->vbars[ii] = MENU__vbarInit(menu, 
										&pFld->rc.ul, 
										&rect, 
										*p++, 
										MAX_EQVALUE, 
										3, 
										1);		
		pFld++;
	}
	
	/*show selected tag*/
	_displayActiveEQIcon(pTmplt);	
}

#pragma CODE_SECTION(MENU__setEq, ".menu_code")
///
/// Function serves as the EQ control menu action handle.
///
/// @param menu
///			Menu handle.
/// @param actID
///			menu action ID.
///
void MENU__setEq(HMENU menu, MENUACTION actID)
{
	st_MENUTMPLT * 	pTmplt;
	st_EQMENU *		pEqMenu;
	int *			pEq;

	/* Load display pattern template. ----------------------------------------*/
	pTmplt  = &MENU_regist[menu].tmplt;
	pEqMenu = (st_EQMENU*)&pTmplt->share;
	pEq     = pEqMenu->pEq+pEqMenu->curBarIdx;
	
	switch ( actID ) 
	{
		case MENU_2NEXT:
			if(*pEq)
			{ 
				*pEq -= 1;
			}
			break;	
			
		case MENU_2PREV:
			if(*pEq < MAX_EQVALUE)
			{
				*pEq += 1;
			}
			break;	
		
		case MENU_SELECT:
			pEqMenu->curBarIdx++;
			pEqMenu->curBarIdx %= EQBAR_MAXNUM;
			_displayActiveEQIcon(pTmplt);
			return;
			
		default:			
			/* Invalid action, simply return. */
			return;	
	}	
	
	MENU__vbarReposition(pEqMenu->vbars[pEqMenu->curBarIdx], *pEq);
	
	// Set EQ values.
	if(SYS_isAudioActive())
	{
		AUDIO_setEQ(nandSysParam.eq.eqBands[nandSysParam.eq.curEqIdx-2]);	
	}
}


#pragma CODE_SECTION(_displayActiveEQIcon, ".menu_code")
// Function redisplays the active bar icon.
static void _displayActiveEQIcon( st_MENUTMPLT * pTmplt )
{
	st_FIELD *		pFld;
	st_POINT 		pnt;
	st_RECT			rect;
	st_SIZE			size;
	st_EQMENU *		pEqMenu;

	// Form rectangle to erase icon.
	rect.ul.x = pTmplt->rect.ul.x;
	rect.ul.y = pTmplt->fld[1].rc.br.y+SPACE_BETWEEN_ICON_AND_EQBARBOTTOM;
	rect.br.x = pTmplt->rect.br.x;
	rect.br.y = pTmplt->rect.br.y;
	LCD_setPen(NULL);
	LCD_setBrush(NULL);
  	LCD_drawRect(&rect);

	// Display icon below active bar.
	LCD_graphSize((ULONG)graf_icon_dir, &size);
	pEqMenu = (st_EQMENU*)&pTmplt->share;
	
	pFld = &pTmplt->fld[pEqMenu->curBarIdx+1];
	pnt.x = ((pFld->rc.ul.x+pFld->rc.br.x)/2)-(size.x/2);
	pnt.y = pFld->rc.br.y+SPACE_BETWEEN_ICON_AND_EQBARBOTTOM+1;
	LCD_setFrame(&pTmplt->rect);
	LCD_loadGraph(&pnt, (ULONG)graf_icon_dir);	
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
