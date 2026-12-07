/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the dDB record info menu.
///
/// <B>REVISION</B>
/// @li 12/22/2003 M.GAO	<br>
///     Initial creation.
/// @li 04/07/2004 M.GAO	<br>
///		Check PC Library DB ID to properly display PC library record info.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"
#include "../system/rtc_inc.h"
#include "../db/db.h"
#include "../ui/playQ.h"


/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU__createDbRecordInfoMenu, ".dbrecordinfo_code")
///
/// Function creates the DB record info menu display. 
///
/// @param menu
///			Menu handle.
///
void MENU__createDbRecordInfoMenu(HMENU menu ) 
{
	st_MENUTMPLT * 		pTmplt;
	st_FIELD *			pFld;
	ULONG				duration;
	ULONG				size;
	char 				artist[ARTIST_CHARNUM];
	char				title[TITLE_CHARNUM];
	char				album[ALBUM_CHARNUM];
	char				strSZ[16];
	char				strTIME[16];
	DB_ID				id;
	
	/* Load display pattern template. -----------------------------------------*/
	pTmplt = &MENU_regist[menu].tmplt;
	
	/* Create the generic part. -----------------------------------------------*/
	MENU__create(menu);
	
	id = DB_rootID((DB_ID)GEN_popStack());	
	if( (id == DBnav.audio)||(id == DBnav.pcaudio) )
	{
		// Pop out DB query info and record buffer from stack.
		UI_interpretAudioRecord ( (st_DBINFO *)GEN_popStack(),
									(USHORT *) GEN_popStack(),
									NULL,
									artist,
									title,
									album,
									NULL,
									NULL,
									NULL,
									&duration,
									&size );	
	}
	else
	{
		UI_interpretIdentifiedHisiRecord( (st_DBINFO *)GEN_popStack(),
									(USHORT *) GEN_popStack(),
									NULL,
									artist,
									title,
									album,
									NULL,
									NULL,
									NULL,
									&duration,
									&size );	
	}
	
	GEN_createSizeString(size, strSZ);
	GEN_createTimeString(duration, strTIME);
	
	pFld = &pTmplt->fld[1];
	// 0: 	artist display data pointer.
	// 1:	title display data pointer.
	// 2:	album display data pointer.
	// 3:	total time display data pointer.
	// 4:	size display data pointer.
	pFld->dptr = (ULONG)artist;
	LCD_printFld(pFld++, NULL);	
								 		
	pFld->dptr = (ULONG)title;
	LCD_printFld(pFld++, NULL);
									 		
	pFld->dptr = (ULONG)album;
	LCD_printFld(pFld++, NULL);
									 		
	pFld->dptr = (ULONG)strTIME;
	LCD_printFld(pFld++, NULL);	
								 		
	pFld->dptr = (ULONG)strSZ;
	LCD_printFld(pFld, NULL);								 		
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
