/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the menu overlap.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
/// @li 06/01/2004 M.GAO	<br>
///		Added SRAM data pointer assertion.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU__preserve, ".menu_code")
///
/// Function checks to preserve MENU to support over-lapped display.
///
/// @param menu
///			Menu handle.
///
void MENU__preserve(HMENU menu) 
{	
	UINT * 				pData;
	UINT	 			len;
	st_MENU_REGIST * 	pReg;
	
	if(Menu.level <= menu )
	{
		/* Top level, nothing needs to be preserved. */
		return;
	}
	
	pReg = &MENU_regist[Menu.level];

	/* Preserve top level displayed contents. */
#ifndef LCD_USEXDATA
	pData = (UINT *)LCD_rdRect(&pReg->tmplt.rect);
	if(!pData) return;

	len = *pData + 1;
	Menu.ovlpDptr = GEN_malloc(len);
	MENU_assert(Menu.ovlpDptr != 0, MENU__OVERLAP);
	GEN_wrSRAM(Menu.ovlpDptr, (unsigned short *)pData, len);
	free(pData);
#else
	Menu.ovlpDptr = (USHORT*)LCD_rdRect(&pReg->tmplt.rect, NULL);
#endif
	
	
	/* Write back previously preserved for current level. */	
	pReg = &MENU_regist[menu];
#ifndef LCD_USEXDATA
	GEN_rdSRAM(pReg->dptr, (unsigned short *)&len, 1);
	len++;
	pData = (UINT *)mmalloc(len);
	GEN_rdSRAM(pReg->dptr, (unsigned short *)pData, len);
	LCD_wrRect(	&pReg->tmplt.rect, (USHORT *)pData );
	free(pData);	
#else
	LCD_wrRect(	&pReg->tmplt.rect, (USHORT *)pReg->dptr );
#endif

}


#pragma CODE_SECTION(MENU__restore, ".menu_code")
///
/// Function checks to restore MENU to support over-lapped display.
///
/// @param menu
///			Menu handle.
///
void MENU__restore(HMENU menu) 
{	
	UINT * 				pData;
	UINT				len;
	HMENU				level;
	st_MENU_REGIST * 	pReg;
		
	if(Menu.level <= menu )
	{
		/* Top level, nothing needs to be restored. */
		return;
	}


	/* Preserve displayed contents for current level. */
	pReg = &MENU_regist[menu];

#ifndef LCD_USEXDATA
	pData = (UINT *)LCD_rdRect(&pReg->tmplt.rect, NULL);
	if(!pData) return;
	
	len = *pData + 1;			
	//MENU_regist[menu].dptr = GEN_malloc(len);		
	GEN_wrSRAM(pReg->dptr, (unsigned short *)pData, len);
	free(pData);		
#else
	LCD_rdRect(&pReg->tmplt.rect, (USHORT*)pReg->dptr);
#endif	
	
	
	/* Restore all levels that is above. */
	pReg = &MENU_regist[menu+1];	
	for( level = menu + 1; level < Menu.level; level++)
	{	
#ifndef LCD_USEXDATA
		GEN_rdSRAM(pReg->dptr, (unsigned short *)&len, 1);
		len++;
		
		pData = (UINT *)malloc(len);
		GEN_rdSRAM(pReg->dptr, (unsigned short *)pData, len);
		LCD_wrRect(	&pReg->tmplt.rect, (USHORT *)pData );
		free(pData);
#else
		LCD_wrRect(&pReg->tmplt.rect, (USHORT*)pReg->dptr);
#endif		
		pReg++;
	}
	
	/* Restore the top levlel display. */
#ifndef LCD_USEXDATA	
	GEN_rdSRAM(Menu.ovlpDptr, (unsigned short *)&len, 1);
	len++;
	
	pData = (UINT *)malloc(len);
	GEN_rdSRAM(Menu.ovlpDptr, (unsigned short *)pData, len);
	LCD_wrRect(	&MENU_regist[Menu.level].tmplt.rect, (USHORT *)pData );
	free(pData);
	GEN_free(Menu.ovlpDptr);	
#else
	LCD_wrRect(&MENU_regist[Menu.level].tmplt.rect, (USHORT*)Menu.ovlpDptr);
	nfree((Ptr)Menu.ovlpDptr);
#endif
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
