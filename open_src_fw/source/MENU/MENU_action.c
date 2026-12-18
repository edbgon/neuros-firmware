/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides menu action function handle.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/18/2004 M.GAO	<br>
///		Do not refresh menu for test jump action.
/// @li 05/15/2004 M.GAO	<br>
///		Shut down scroll timer upon menu close.

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "../timer/timer.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
#pragma CODE_SECTION(MENU_action, ".menu_code")
///
/// Function responds to various action request posted to the specified MENU.
///
/// @param menu
///			Menu handle.
/// @param actID
///			Menu action ID.
///
void MENU_action(HMENU menu, MENUACTION actID)
{
	
	HMENU 			hmenu = menu;
	UINT *			pData;
	UINT			len;
	short			ii, jj;
	st_MENUTMPLT *	pTmplt;
	st_MENU_REGIST *pReg;
	
	menu = MENU__getIdx(menu);
	if( menu == INVALID_MENU_HDL) return;

	pReg = &MENU_regist[menu];
	pTmplt = &pReg->tmplt;
	
	if(actID == MENU_CLOSE )
	{
		LCD_OVLPDISABLE(pTmplt);

		// Check to close any related blinking items if any.
		/*
		for(jj = 0; jj < MENU_MAXBLINK; jj++)
		{				
			if(BLINK_regist[jj].menu == ii)	MENU_blinkStop(jj);
		}			
		*/
		
		// Refresh display.
		pReg = &MENU_regist[0];
		for(ii = 0; ii < menu; ii++)
		{		
			if(pReg->dptr)
			{
#ifndef LCD_USEXDATA
				// Restore the previous level display.
				GEN_rdSRAM(pReg->dptr, (unsigned short *)&len, 1);
				len++;
				pData = (UINT *)malloc(len);
				GEN_rdSRAM(pReg->dptr, (unsigned short *)pData, len);
				LCD_wrRect(	&pReg->tmplt.rect, (USHORT *)pData );
				free(pData);
				GEN_free(pReg->dptr);
#else
				LCD_wrRect(&pReg->tmplt.rect, (USHORT*)pReg->dptr);
				nfree((Ptr)pReg->dptr);
#endif
			}
			
			pReg++;
		}	
		
		/* Reset the menu level control. */
		Menu.level = menu - 1;

		/* If scroll bar present, release it. */
		if(pTmplt->sbar != INVALID_SBAR_HDL)
		{			
			MENU__sbarDelete(pTmplt->sbar);
		}

		// Check to do pattern dependent clean-up.
		switch(pTmplt->pattern)
		{
		case DP_EQ:
			// Delete the value bars.
			for(ii=0;ii<EQBAR_MAXNUM;ii++)
			{
				MENU__vbarDelete(pTmplt->share.eq.vbars[ii]);
			}
			break;
		case DP_PLAYER:
			MENU__vbarDelete(pTmplt->share.play.vbar); 
			// Run through.
		case DP_LISTMENU:
			TMR_delete(TMR_TXTSCROLL);
			break;
		case DP_CONTRAST:
			MENU__vbarDelete(pTmplt->share.contrast.vbar); 
			break;
		case DP_XIMTXT:
		case DP_GTUNER:		// bobris: the tuner switches the mic off
		case DP_METRO:		// bobris: the metronome stops the clicks
		case DP_SPECTRUM:	// bobris: the analyzer switches the mic off
		case DP_LYRICS:		// bobris: the lyrics stop their timer
		case DP_COVER:		// bobris: the cover stops its timer
			pTmplt->action(menu, actID);
			break;
		}

  		// Reset MENU registration. 
		pTmplt->sbar = INVALID_SBAR_HDL;
		
		// Delete menu handle.
		MENU__deleteHdl(hmenu);
		
		// Refresh upper level menu if available.
		if(Menu.level>-1) MENU__refresh(Menu.level);
	}
	else
	{	
		if( (MENU_TPREV == actID)||
			(MENU_TNEXT == actID)||
			(MENU_TSELECT == actID) )
		{
			pTmplt->action(menu, actID);
		}
		else
		{
			MENU__preserve(menu);
			
			pTmplt->action(menu, actID);
			
			MENU__restore(menu);
			
			MENU__refresh(menu);
		}
	}
}

#pragma CODE_SECTION(MENU__nullAction, ".menu_code")
///
/// Function serves as the NULL action handle.
void MENU__nullAction( HMENU menu, MENUACTION actID) 
{

}
/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
