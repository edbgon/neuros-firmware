/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the myfi channel window menu.
///
/// <B>REVISION</B>
/// @li 12/30/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static void _createChannelString(char *, USHORT);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU__createMyfiChannelMenu, ".myfichannel_code")
///
/// Function creates the myfi channel window display. 
///
/// @param menu
///			Menu handle.
///
void MENU__createMyfiChannelMenu(HMENU menu ) 
{
	st_MENUTMPLT * 			pTmplt;
	st_FIELD *				pFld;
	st_MYFICHANNELMENU *	pChannelMenu;
	char 					strStation[6];
	USHORT					ii;
	
	/* Load display pattern template. ----------------------------------------*/
	pTmplt 	     = &MENU_regist[menu].tmplt;
	pChannelMenu = (st_MYFICHANNELMENU*)&pTmplt->share; 
	
	/* Create shadowed frame. -------------------------------------------------*/
	MENU__createShadow(&pTmplt->rect);
	
	/* Display channel text. */
	pFld = &pTmplt->fld[0];	
	for(ii = 0; ii < 3; ii++)
	{	
		pFld->rc.ul.x += pTmplt->rect.ul.x;		
		pFld->rc.ul.y += pTmplt->rect.ul.y;		
		pFld->rc.br.x += pTmplt->rect.ul.x;		
		pFld->rc.br.y += pTmplt->rect.ul.y;		
		LCD_printFld(pFld++, NULL);
	}

	_createChannelString(strStation, *(pChannelMenu->pChannel));
	pFld = &pTmplt->fld[1];
	pFld->dptr = (ULONG)strStation;
	LCD_printFld(pFld, NULL);			
}

#pragma CODE_SECTION(MENU__myfiChannelControl, ".myfichannel_code")
///
/// Function controls the myfi channel window.
///
/// @param menu
///			Menu handle.
/// @param actID
///			List menu action ID.
///
void MENU__myfiChannelControl( HMENU menu, MENUACTION actID) 
{	
	st_MENUTMPLT *			pTmplt;
	st_FIELD *				pFld;
	st_MYFICHANNELMENU *	pChannelMenu;
	int *					pChannel;
	char 					strStation[6];


	/* Load display pattern template. ----------------------------------------*/
	pTmplt       = &MENU_regist[menu].tmplt;
	pChannelMenu = (st_MYFICHANNELMENU*)&pTmplt->share; 
	
	pChannel     = pChannelMenu->pChannel;
	
	switch ( actID ) 
	{
		case MENU_2NEXT:
			if( *pChannel <= pChannelMenu->minChannel)	return;
			*pChannel -= 2;
			break;
			
		case MENU_2PREV:
			if( *pChannel >= pChannelMenu->maxChannel ) return;
			*pChannel += 2;
			break;	
	}
	
	pFld = &pTmplt->fld[1];
	LCD_setPen(NULL);
	LCD_setBrush(NULL);
	LCD_drawRect(&pFld->rc);
	_createChannelString(strStation, *pChannel);
	pFld->dptr = (ULONG)strStation;
	LCD_printFld(pFld, NULL);	
}

#pragma CODE_SECTION(_createChannelString, ".myfichannel_code")
static void _createChannelString(char * strStation, USHORT channel)
{
	int ii;
	
	ii = GEN_int2ASCII( channel, strStation, FALSE, 0);
	
	/* Insert '.' */
	strStation[ii+1] = 0;
	strStation[ii] = strStation[ii-1];
	strStation[ii-1] = '.';
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
