/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to initialize the menu moduel.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU_init, ".menu_code")
///
/// Function initialized the MENU module. 
///
void MENU_init(void)
{
	UINT				ii;
	st_SBAR_REGIST * 	pSbarReg = &SBAR_regist[0];
	st_VBAR_REGIST * 	pVbarReg = &VBAR_regist[0];
	st_BLINK_REGIST* 	pBlinkReg= &BLINK_regist[0];
	USHORT *			pD;
	Menu.level = -1;
	
	pD = &MENU_id[0];
	for(ii = 0; ii < MENU_MAXMENU+1; ii++) *pD++ = 0;
	
	for(ii = 0; ii < MENU_MAXSBAR; ii++)
	{
		pSbarReg->free = TRUE;
		pSbarReg++;
	}

	for(ii = 0; ii < MENU_MAXVBAR; ii++)
	{
		pVbarReg->free = TRUE;
		pVbarReg++;
	}

	for(ii = 0; ii < MENU_MAXBLINK; ii++)
	{
		pBlinkReg->free = TRUE;		
		pBlinkReg->menu = INVALID_MENU_HDL;
		pBlinkReg++;
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
