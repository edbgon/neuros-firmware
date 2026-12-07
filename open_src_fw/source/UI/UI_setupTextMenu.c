/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides functions to setup text menu display buffer.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static ULONG _getRomDptr(UINT, ULONG);

/*-- STATIC DATA ------------------------------------------------------------*/
		
/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_setupTextMenu, ".sram3_resident")
///
/// Function loads text menu controls into global menu buffer and ready the
/// menu creation function.
///
/// @param tmpltStart
///			Text menu template data pointer.
///	@param pValue
///			Selected item value pointer.
/// @param pActvItem
///			Active item value pointer if not NULL.
/// @param icon
///			Associated item icon ID.
///
void UI_setupTextMenu( 	ULONG 		tmpltStart,
						UINT * 		pValue,
						UINT *		pActvItem,
						ITEMICONCTL	icon )
{
	UINT 		topItem;
	UINT 		actvItem;
	USHORT * 	pD;
	
	UI_assert((USHORT)pValue, UI_SETUPTEXTMENU);
	//UI_assert((USHORT)pActvItem, UI_SETUPTEXTMENU2);

	if(pActvItem) actvItem = *pActvItem;
	else          actvItem = *pValue;
	
	/* Calculate top item and adjust active item. */
	topItem = (actvItem>MENU_MAXITEMPERSCREEN)? actvItem-MENU_MAXITEMPERSCREEN+1 : 1;
	actvItem -= topItem;
	
	pD = (USHORT *)&MENU_buf[0];
	*pD++ = DP_LISTMENU;	
	GEN_readXdata(tmpltStart, pD++, 1); 	// itemNum				
	*pD++ = actvItem;						// actvItem				
	*pD++ = topItem; 						// topItem
	*pD++ = icon; 							// itemicon.
	*pD++ = ((ULONG)_getRomDptr>>16);
	*pD++ = ((ULONG)_getRomDptr) & 0xFFFF;
				
	*pD++ = (USHORT)(tmpltStart>>16);		// getdptr controls
	*pD++ = (USHORT)(tmpltStart & 0xFFFF);
				
	*pD++ = (USHORT)pValue;					// pValue
	*pD   = (USHORT)pActvItem;				// pActvItem
	
}

#pragma CODE_SECTION(_getRomDptr, ".sram3_resident")
// Function returns data pointer of given menu item.
static ULONG _getRomDptr( UINT item, ULONG ctl ) 
{
	ULONG dptr;
	GEN_readXdata( ctl + (item<<1) + 2, (USHORT *)&dptr, 2);
	return dptr;
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
