/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the preset view menu.
///
/// <B>REVISION</B>
/// @li 12/22/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_main.h"
#include "menu.h"
#include "menu_assert.h"
#include "tmplt.h"
#include "../ui/ui.h"
#include "../db/db.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU__createPresetMenu, ".menu_code")
///
/// Function creates the preset view menu display. 
///
/// @param menu
///			Menu handle.
///
void MENU__createPresetMenu(HMENU menu ) 
{
	st_MENUTMPLT * 	pTmplt;
	st_FIELD *		pFld;
	st_RECT			rect;
	st_PRESET * 	pPreset = &nandSysParam.preset[1];
	st_AUDIOPRESET *pA;
	USHORT 			ii;
	ULONG			iconPtr;
	USHORT			buf[DB_MAXRECLEN];
	DB_HDL			hdl;
	
	/* Load display pattern template. -----------------------------------------*/
	pTmplt = &MENU_regist[menu].tmplt;
	
	/* Create the generic part. -----------------------------------------------*/
	MENU__create(menu);
		
	/* Points to first preset display field. */
	pFld = &pTmplt->fld[2];	
	for(ii = 1; ii <= 5; ii++)
	{
		pA = &pPreset->share.audio;
		
		if(UI_isPresetValid(ii) == TRUE)
		{
			switch(pPreset->type)
			{
				case PRESET_RADIO:
				{
					char 			strStation[9];
					char *			pC = &strStation[0];
					
					pFld->dptr = (ULONG)graf_icon_fm_preset;
					LCD_printFld(pFld++, NULL);
					
					/* Station to string. */
					pC += GEN_int2ASCII( pPreset->share.radio.station, 
										strStation, FALSE, 0);
			
					/* Insert '.MHz' */
					*pC = *(pC-1);
					*(pC-1) = '.';
					pC++;
					*pC++ = 'M';
					*pC++ = 'H';
					*pC++ = 'z';
					*pC = 0;
					pFld->dptr = (ULONG)strStation;	
					LCD_printFld(pFld++, NULL);	
					break;
				}					
				case PRESET_PLAYLIST:
				{
					iconPtr = (ULONG)graf_icon_playlist_preset;
					break;
				}
				case PRESET_ARTIST:
				{
					iconPtr = (ULONG)graf_icon_artist_preset;
					break;
				}
				case PRESET_GENRE:
				{
					iconPtr = (ULONG)graf_icon_genre_preset;
					break;
				}
				case PRESET_ALBUM:
				{
					iconPtr = (ULONG)graf_icon_album_preset;
					break;
				}
				case PRESET_RECORDINGS:
				{
					iconPtr = (ULONG)graf_icon_recording_preset;
					break;
				}
				default:
				{
					iconPtr = (ULONG)graf_icon_track_preset;
					break;
				}
			}	
			if(pPreset->type != PRESET_RADIO)
			{
				if(pPreset->type == PRESET_SONGS)
					hdl = DB_queryFirst(pA->dbId, pA->fldIdx, pA->fldEntry, pA->dbEntry, buf);
				else 
					hdl = DB_queryFirst(DB_childID(pA->dbId, pA->fldIdx), 0, 0, pA->fldEntry, buf);
					
				if(hdl == DB_INVALID_HDL)
				{
					SYS_breakPreset(ii);	
					pFld++;
					pFld->dptr = (ULONG)text_invalidPreset;		
					LCD_printFld(pFld++, NULL);				
				}
				else
				{
					pFld->dptr = iconPtr;
					LCD_printFld(pFld++, NULL);
					
					pFld->dptr = (ULONG)buf+3;
					LCD_printFld(pFld++, NULL);
					DB_queryClose(hdl);
				}
			}		
		}
		else 
		{
			pFld++;
			pFld->dptr = (ULONG)text_invalidPreset;		
			LCD_printFld(pFld++, NULL);			
		}
		pFld++;
		pPreset++;		
	}
}
				

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
